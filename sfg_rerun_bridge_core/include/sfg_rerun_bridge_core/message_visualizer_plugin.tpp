#pragma once

#include "sfg_rerun_bridge_core/message_visualizer_plugin.hpp"
#include "sfg_rerun_bridge_core/constants.hpp"

#define STRINGIFY(x) #x

namespace sfg_rerun_bridge_core
{
    template <typename Derived, typename... MsgTypes>
    const std::unordered_map<rclcpp::QosPolicyKind, rcl_interfaces::msg::ParameterDescriptor> MessageVisualizerPlugin<Derived, MsgTypes...>::s_qos_override_options = {
        {rclcpp::QosPolicyKind::Reliability, rcl_interfaces::msg::ParameterDescriptor()
                                                 .set__description("The reliability policy to use for the subscription.")
                                                 .set__additional_constraints("plugin_name:=sfg_rerun_bridge_gui_plugins::DropdownParameterValueGui dropdown_values:=system_default,reliable,best_effort")},
        {rclcpp::QosPolicyKind::Durability, rcl_interfaces::msg::ParameterDescriptor()
                                                .set__description("The durability policy to use for the subscription.")
                                                .set__additional_constraints("plugin_name:=sfg_rerun_bridge_gui_plugins::DropdownParameterValueGui dropdown_values:=system_default,transient_local,volatile")},
        {rclcpp::QosPolicyKind::History, rcl_interfaces::msg::ParameterDescriptor()
                                             .set__description("The history policy to use for the subscription.")
                                             .set__additional_constraints("plugin_name:=sfg_rerun_bridge_gui_plugins::DropdownParameterValueGui dropdown_values:=system_default,keep_last,keep_all")},
        {rclcpp::QosPolicyKind::Depth, rcl_interfaces::msg::ParameterDescriptor()
                                           .set__description("The depth of the subscription's message queue.")
                                           .set__additional_constraints("")},
    };

    template <typename Derived, typename... MsgTypes>
    void MessageVisualizerPlugin<Derived, MsgTypes...>::initialize_internal(
        const std::string &plugin_name,
        const std::string &identifier,
        rerun::RecordingStream *recording_stream,
        rclcpp::Node *node,
        rclcpp::ParameterEventHandler *parameter_event_handler,
        tf2_ros::Buffer *tf_buffer,
        const std::unordered_map<std::string, rclcpp::ParameterValue> &initial_parameters)
    {
        static_assert(
            std::is_same_v<decltype(Derived::s_topic_parameter_names), const std::array<std::string, sizeof...(MsgTypes)>>,
            STRINGIFY(Derived::s_topic_parameter_names) " must be of type 'const std::array<std::string, N>' where N is the number of message types.");

        if constexpr (sizeof...(MsgTypes) > s_max_supported_msg_types)
        {
            throw std::invalid_argument("A maximum of " + std::to_string(s_max_supported_msg_types) + " message types is supported.");
        }

        for (const auto &topic_parameter_name : Derived::s_topic_parameter_names)
        {
            if (!std::regex_match(topic_parameter_name, std::regex(constants::topic_parameter_name_regex)))
            {
                throw std::invalid_argument("Topic parameter name '" + topic_parameter_name + "' is invalid. It has to match the regex '" + constants::topic_parameter_name_regex + "'.");
            }
        }

        VisualizerPluginTemplate<Derived>::initialize_internal(
            plugin_name,
            identifier,
            recording_stream,
            node,
            parameter_event_handler,
            tf_buffer,
            initial_parameters);

        initialize_subscribers(std::index_sequence_for<MsgTypes...>{});

        if constexpr (!s_is_single_message)
        {
            m_storage.m_synchronizer = std::apply(
                [&](auto &...subscribers)
                {
                    // Make the queue size configurable via a global parameter.
                    return std::make_unique<typename MultiSubscriberStorage::Synchronizer>(
                        typename MultiSubscriberStorage::SyncPolicy(
                            this->get_parameter(constants::sync_policy_queue_size_parameter_name).as_int()),
                        subscribers...);
                },
                m_storage.m_subscribers);
            register_callback(std::index_sequence_for<MsgTypes...>{});
        }
    }

    template <typename Derived, typename... MsgTypes>
    void MessageVisualizerPlugin<Derived, MsgTypes...>::declare_parameters()
    {
        VisualizerPluginTemplate<Derived>::declare_parameters();
        declare_parameters_impl(std::index_sequence_for<MsgTypes...>{});
    }

    template <typename Derived, typename... MsgTypes>
    void MessageVisualizerPlugin<Derived, MsgTypes...>::parameter_changed_callback(const rclcpp::Parameter &parameter)
    {
        VisualizerPluginTemplate<Derived>::parameter_changed_callback(parameter);
        parameter_changed_callback_impl(std::index_sequence_for<MsgTypes...>{}, parameter);
    }

    template <typename Derived, typename... MsgTypes>
    template <typename... Args>
    void MessageVisualizerPlugin<Derived, MsgTypes...>::invoke_callback(Args &&...args)
    {
        try
        {
            callback(std::forward<decltype(args)>(args)...);
        }
        catch (const std::exception &exception)
        {
            RCLCPP_ERROR_THROTTLE(
                this->m_node->get_logger(),
                *(this->m_node->get_clock()),
                1000,
                "Visualizer '%s' of type '%s' threw an exception while invoking callback: %s",
                this->get_identifier().c_str(),
                this->m_plugin_name.c_str(),
                exception.what());
        }
    }

    template <typename Derived, typename... MsgTypes>
    std::string MessageVisualizerPlugin<Derived, MsgTypes...>::get_topic_parameter_sub_namespace(size_t index) const
    {
        return constants::topic_parameters_sub_namespace + ("." + Derived::s_topic_parameter_names[index]);
    }

    template <typename Derived, typename... MsgTypes>
    std::string MessageVisualizerPlugin<Derived, MsgTypes...>::get_topic_qos_parameter_sub_namespace(size_t index) const
    {
        return get_topic_parameter_sub_namespace(index) + constants::topic_qos_parameters_sub_namespace;
    }

    template <typename Derived, typename... MsgTypes>
    std::string MessageVisualizerPlugin<Derived, MsgTypes...>::get_default_topic_name(size_t) const
    {
        return "";
    }

    template <typename Derived, typename... MsgTypes>
    rclcpp::QoS MessageVisualizerPlugin<Derived, MsgTypes...>::get_qos(size_t index) const
    {
        auto qos = rclcpp::SystemDefaultsQoS();

        for (const auto &[policy, descriptor] : s_qos_override_options)
        {
            const auto parameter_name = get_topic_qos_parameter_sub_namespace(index) + "." + rclcpp::qos_policy_kind_to_cstr(policy);
            const auto parameter_value = this->get_parameter(parameter_name).get_parameter_value();
            rclcpp::detail::apply_qos_override(policy, parameter_value, qos);
        }

        return qos;
    }

    template <typename Derived, typename... MsgTypes>
    void MessageVisualizerPlugin<Derived, MsgTypes...>::declare_qos_parameters(size_t index)
    {
        auto qos = rclcpp::SystemDefaultsQoS();

        for (const auto &[policy, descriptor] : s_qos_override_options)
        {
            const auto parameter_name = get_topic_qos_parameter_sub_namespace(index) + "." + rclcpp::qos_policy_kind_to_cstr(policy);
            this->declare_parameter(parameter_name, rclcpp::detail::get_default_qos_param_value(policy, qos), descriptor);
        }
    }

    template <typename Derived, typename... MsgTypes>
    template <size_t... Indices>
    void MessageVisualizerPlugin<Derived, MsgTypes...>::parameter_changed_callback_impl(std::index_sequence<Indices...>, const rclcpp::Parameter &parameter)
    {
        (
            [&]
            {
                const std::string topic_parameter_namespace = this->get_parameter_name(get_topic_parameter_sub_namespace(Indices));

                if (parameter.get_name().find(topic_parameter_namespace, 0) == 0)
                {
                    initialize_subscriber<Indices>();
                }
            }(),
            ...);
    }

    // We use std::index_sequence to unpack the parameter packs for both the subscribers
    // tuple and the placeholders tuple. This allows us to programmatically bind
    // the synchronizer's callback to our class method for a variable number of topics.
    template <typename Derived, typename... MsgTypes>
    template <size_t... Indices>
    void MessageVisualizerPlugin<Derived, MsgTypes...>::initialize_subscribers(std::index_sequence<Indices...>)
    {
        (initialize_subscriber<Indices>(), ...);
    }

    template <typename Derived, typename... MsgTypes>
    template <size_t Index>
    void MessageVisualizerPlugin<Derived, MsgTypes...>::initialize_subscriber()
    {
        const auto topic_parameter_name = get_topic_parameter_sub_namespace(Index) + constants::topic_name_parameter_name_suffix;
        const auto topic_name = this->get_parameter(topic_parameter_name).as_string();
        const auto qos = get_qos(Index);

        if (topic_name == get_default_topic_name(Index))
        {
            return;
        }

        try
        {
            if constexpr (s_is_single_message)
            {
                std::get<Index>(m_storage.m_subscribers) = this->m_node->template create_subscription<typename SingleSubscriberStorage::MsgType>(
                    topic_name,
                    qos,
                    [this](const typename SingleSubscriberStorage::MsgType::ConstSharedPtr &msg)
                    {
                        invoke_callback(std::forward<decltype(msg)>(msg));
                    });
            }
            else
            {
                std::get<Index>(m_storage.m_subscribers).subscribe(this->m_node, topic_name, qos.get_rmw_qos_profile());
            }
        }
        catch (const std::exception &exception)
        {
            RCLCPP_ERROR(
                this->m_node->get_logger(),
                "Visualizer '%s' of type '%s' threw an exception while subscribing to topic '%s': %s",
                this->get_identifier().c_str(),
                this->m_plugin_name.c_str(),
                topic_name.c_str(),
                exception.what());
        }
    }

    // Normally you could just use a lambda to register the callback and save yourself
    // the hassle of this template function mess, e.g.
    //
    // m_synchronizer->registerCallback(
    //     [this](const typename MsgTypes::ConstSharedPtr &...msgs)
    //     {
    //         callback(msgs...);
    //     });
    //
    // However, this does not work in ROS2 Humble because message_filters::Synchronizer internally
    // always adds a callback with 9 parameters regardless of how many message parameters are actually used:
    //
    // - https://github.com/ros2/message_filters/blob/humble/include/message_filters/signal9.h#L169-L281
    //
    // This results in a compilation error due to the lambda
    // not being callable with the wrong number of arguments.
    //
    // On the flip side, std::bind works because it accepts an arbitrary number
    // of parameters and simply ignores the excess ones. Hence, this shit...
    template <typename Derived, typename... MsgTypes>
    template <size_t... Indices>
    void MessageVisualizerPlugin<Derived, MsgTypes...>::register_callback(std::index_sequence<Indices...>)
    {
        constexpr auto placeholders = std::make_tuple(
            std::placeholders::_1, std::placeholders::_2, std::placeholders::_3,
            std::placeholders::_4, std::placeholders::_5, std::placeholders::_6,
            std::placeholders::_7, std::placeholders::_8, std::placeholders::_9);

        auto function = [this](const typename MsgTypes::ConstSharedPtr &...msgs)
        {
            invoke_callback(std::forward<decltype(msgs)>(msgs)...);
        };

        m_storage.m_synchronizer->registerCallback(std::bind(function, std::get<Indices>(placeholders)...));
    }

    template <typename Derived, typename... MsgTypes>
    template <size_t... Indices>
    void MessageVisualizerPlugin<Derived, MsgTypes...>::declare_parameters_impl(std::index_sequence<Indices...>)
    {

        (
            [&]
            {
                auto topic_parameter_name = get_topic_parameter_sub_namespace(Indices) + constants::topic_name_parameter_name_suffix;
                auto msg_type = std::string(rosidl_generator_traits::name<typename std::tuple_element<Indices, MsgTypesTuple>::type>());

                this->declare_parameter(
                    topic_parameter_name,
                    get_default_topic_name(Indices),
                    rcl_interfaces::msg::ParameterDescriptor()
                        .set__description("The name of the topic to subscribe to. An empty string disables the subscriber.")
                        .set__additional_constraints("plugin_name:=sfg_rerun_bridge_gui_plugins::TopicNameParameterValueGui msg_type:=" + msg_type));
                declare_qos_parameters(Indices);
            }(),
            ...);
    }
}

#undef STRINGIFY