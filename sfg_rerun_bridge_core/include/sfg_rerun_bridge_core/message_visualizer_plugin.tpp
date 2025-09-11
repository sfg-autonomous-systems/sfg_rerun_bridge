#pragma once

#include "sfg_rerun_bridge_core/message_visualizer_plugin.hpp"

#define STRINGIFY(x) #x

namespace sfg_rerun_bridge_core
{
    template <typename Derived, typename... MsgTypes>
    void MessageVisualizerPlugin<Derived, MsgTypes...>::declare_plugin_parameters() {}

    template <typename Derived, typename... MsgTypes>
    template <typename ValueType, typename MemberType>
    auto MessageVisualizerPlugin<Derived, MsgTypes...>::declare_plugin_parameter(const std::string &name, const std::string &description, const ValueType &default_value, MemberType Derived::*member)
    {
        const auto parameter_name = s_plugin_parameters_sub_namespace + name;

        m_plugin_parameter_updaters[get_parameter_name(parameter_name)] = [&](const rclcpp::Parameter &parameter)
        {
            static_cast<Derived *>(this)->*member = parameter.get_value<ValueType>();
        };

        rclcpp::ParameterValue default_parameter_value = rclcpp::ParameterValue(default_value);
        auto iterator = m_initial_parameters.find(std::string(s_plugin_parameters_sub_namespace).substr(1) + name);

        if (iterator != m_initial_parameters.end())
        {
            default_parameter_value = iterator->second;
        }

        return declare_parameter(parameter_name, description, default_parameter_value);
    }

    template <typename Derived, typename... MsgTypes>
    void MessageVisualizerPlugin<Derived, MsgTypes...>::initialize(
        rerun::RecordingStream *recording_stream,
        rclcpp::Node *node,
        rclcpp::ParameterEventHandler *parameter_event_handler,
        tf2_ros::Buffer *tf_buffer,
        const std::string &identifier,
        const std::map<std::string, rclcpp::ParameterValue> &initial_parameters)
    {
        static_assert(
            Derived::s_topic_parameter_names.size() == sizeof...(MsgTypes),
            "The number of topic names in " STRINGIFY(Derived::s_topic_parameter_names) " must match the number of message types.");

        if constexpr (sizeof...(MsgTypes) > s_max_supported_msg_types)
        {
            throw std::invalid_argument("A maximum of " + std::to_string(s_max_supported_msg_types) + " message types is supported.");
        }

        MessageVisualizerPluginBase::initialize(recording_stream, node, parameter_event_handler, tf_buffer, identifier, initial_parameters);
        initialize_subscribers(std::index_sequence_for<MsgTypes...>{});

        if constexpr (!s_is_single_message)
        {
            m_storage.m_synchronizer = std::apply(
                [&](auto &...subscribers)
                {
                    // Make the queue size configurable via a global parameter.
                    return std::make_shared<typename MultiSubscriberStorage::Synchronizer>(typename MultiSubscriberStorage::SyncPolicy(get_sync_policy_queue_size()), subscribers...);
                },
                m_storage.m_subscribers);
            register_callback(std::index_sequence_for<MsgTypes...>{});
        }
    }

    template <typename Derived, typename... MsgTypes>
    void MessageVisualizerPlugin<Derived, MsgTypes...>::cleanup()
    {
        m_plugin_parameter_updaters.clear();
        MessageVisualizerPluginBase::cleanup();
    }

    template <typename Derived, typename... MsgTypes>
    void MessageVisualizerPlugin<Derived, MsgTypes...>::declare_parameters()
    {
        MessageVisualizerPluginBase::declare_parameters();
        declare_parameters_impl(std::index_sequence_for<MsgTypes...>{});
        declare_plugin_parameters();
    }

    template <typename Derived, typename... MsgTypes>
    void MessageVisualizerPlugin<Derived, MsgTypes...>::parameter_changed_callback(const rclcpp::Parameter &parameter)
    {
        MessageVisualizerPluginBase::parameter_changed_callback(parameter);
        parameter_changed_callback_impl(std::index_sequence_for<MsgTypes...>{}, parameter);

        auto iterator = m_plugin_parameter_updaters.find(parameter.get_name());

        if (iterator != m_plugin_parameter_updaters.end())
        {
            iterator->second(parameter);
        }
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
                m_node->get_logger(),
                *(m_node->get_clock()),
                1000,
                "%s '%s' failed to visualize message: %s",
                typeid(Derived).name(),
                get_identifier(),
                exception.what());
        }
    }

    template <typename Derived, typename... MsgTypes>
    std::string MessageVisualizerPlugin<Derived, MsgTypes...>::get_topic_parameter_sub_namespace(size_t index) const
    {
        return ".topics." + Derived::s_topic_parameter_names[index] + ".";
    }

    template <typename Derived, typename... MsgTypes>
    std::string MessageVisualizerPlugin<Derived, MsgTypes...>::get_default_topic_name(size_t index) const
    {
        return get_identifier() + "/" + Derived::s_topic_parameter_names[index];
    }

    template <typename Derived, typename... MsgTypes>
    rclcpp::QoS MessageVisualizerPlugin<Derived, MsgTypes...>::get_qos(size_t index) const
    {
        auto qos = rclcpp::SystemDefaultsQoS();

        for (const auto &policy : s_qos_override_options)
        {
            const auto parameter_name = get_topic_parameter_sub_namespace(index) + rclcpp::qos_policy_kind_to_cstr(policy);
            const auto parameter_value = get_parameter(parameter_name).get_parameter_value();
            rclcpp::detail::apply_qos_override(policy, parameter_value, qos);
        }

        return qos;
    }

    template <typename Derived, typename... MsgTypes>
    void MessageVisualizerPlugin<Derived, MsgTypes...>::declare_qos_parameters(size_t index)
    {
        auto qos = rclcpp::SystemDefaultsQoS();

        for (const auto &policy : s_qos_override_options)
        {
            const auto parameter_name = get_topic_parameter_sub_namespace(index) + rclcpp::qos_policy_kind_to_cstr(policy);
            declare_parameter(parameter_name, "", rclcpp::detail::get_default_qos_param_value(policy, qos));
        }
    }

    template <typename Derived, typename... MsgTypes>
    template <size_t... Indices>
    void MessageVisualizerPlugin<Derived, MsgTypes...>::parameter_changed_callback_impl(std::index_sequence<Indices...>, const rclcpp::Parameter &parameter)
    {
        (
            [&]
            {
                const std::string topic_parameter_name = get_parameter_name(get_topic_parameter_sub_namespace(Indices));

                if (parameter.get_name().rfind(topic_parameter_name, 0) == 0)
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
        const auto topic_parameter_name = get_topic_parameter_sub_namespace(Index) + s_topic_name_parameter_name_suffix;
        const auto topic_name = get_parameter(topic_parameter_name).as_string();
        const auto qos = get_qos(Index);

        if constexpr (s_is_single_message)
        {
            std::get<Index>(m_storage.m_subscribers) = m_node->template create_subscription<typename SingleSubscriberStorage::MsgType>(
                topic_name,
                qos,
                [this](const typename SingleSubscriberStorage::MsgType::ConstSharedPtr msg)
                {
                    invoke_callback(std::forward<decltype(msg)>(msg));
                });
        }
        else
        {
            std::get<Index>(m_storage.m_subscribers).subscribe(m_node, topic_name, qos.get_rmw_qos_profile());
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
    // However, this does not work because message_filters::Synchronizer internally
    // (at least in Humble) always adds a callback with 9 parameters regardless of
    // how many message parameters are actually used:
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
        auto function = [&](size_t index)
        {
            auto topic_parameter_name = get_topic_parameter_sub_namespace(index) + s_topic_name_parameter_name_suffix;
            declare_parameter(
                topic_parameter_name,
                "The " + Derived::s_topic_parameter_names[index] + " topic " + get_identifier() + " will subscribe to.",
                get_default_topic_name(index));
            declare_qos_parameters(index);
        };

        (function(Indices), ...);
    }
}

#undef STRINGIFY