#pragma once

#include "sfg_rerun_bridge_core/message_visualizer_plugin.hpp"

#define STRINGIFY(x) #x

namespace sfg_rerun_bridge_core
{
    template <typename Derived, typename... MsgTypes>
    void MessageVisualizerPlugin<Derived, MsgTypes...>::initialize(
        rerun::RecordingStream *recording_stream,
        rclcpp::Node *node,
        rclcpp::ParameterEventHandler *parameter_event_handler,
        tf2_ros::Buffer *tf_buffer,
        const std::string &identifier)
    {
        static_assert(
            Derived::s_topic_parameter_names.size() == sizeof...(MsgTypes),
            "The number of topic names in " STRINGIFY(Derived::s_topic_parameter_names) " must match the number of message types.");

        constexpr size_t max_supported_msg_types = 9;

        if constexpr (sizeof...(MsgTypes) > max_supported_msg_types)
        {
            throw std::invalid_argument("A maximum of " + std::to_string(max_supported_msg_types) + " message types is supported.");
        }

        MessageVisualizerPluginBase::initialize(recording_stream, node, parameter_event_handler, tf_buffer, identifier);

        m_synchronizer = std::apply(
            [&](auto &...subscribers)
            {
                // Make the queue size configurable via a global parameter.
                return std::make_shared<Synchronizer>(SyncPolicy(get_sync_policy_queue_size()), subscribers...);
            },
            m_subscribers);
        register_callback(std::index_sequence_for<MsgTypes...>{});
        initialize_subscribers(std::index_sequence_for<MsgTypes...>{});
    }

    template <typename Derived, typename... MsgTypes>
    void MessageVisualizerPlugin<Derived, MsgTypes...>::parameter_changed_callback(const rclcpp::Parameter &parameter)
    {
        MessageVisualizerPluginBase::parameter_changed_callback(parameter);
        parameter_changed_callback_impl(std::index_sequence_for<MsgTypes...>{}, parameter);
    }

    template <typename Derived, typename... MsgTypes>
    void MessageVisualizerPlugin<Derived, MsgTypes...>::declare_parameters()
    {
        MessageVisualizerPluginBase::declare_parameters();
        declare_parameters_impl(std::index_sequence_for<MsgTypes...>{});
    }

    template <typename Derived, typename... MsgTypes>
    void MessageVisualizerPlugin<Derived, MsgTypes...>::undeclare_parameters()
    {
        undeclare_parameters_impl(std::index_sequence_for<MsgTypes...>{});
        MessageVisualizerPluginBase::undeclare_parameters();
    }

    // We use std::index_sequence to unpack the parameter packs for both the subscribers
    // tuple and the placeholders tuple. This allows us to programmatically bind
    // the synchronizer's callback to our class method for a variable number of topics.
    template <typename Derived, typename... MsgTypes>
    template <size_t... Is>
    void MessageVisualizerPlugin<Derived, MsgTypes...>::initialize_subscribers(std::index_sequence<Is...>)
    {
        (initialize_subscriber<Is>(), ...);
    }

    template <typename Derived, typename... MsgTypes>
    template <size_t I>
    void MessageVisualizerPlugin<Derived, MsgTypes...>::initialize_subscriber()
    {
        const auto full_topic_parameter_name = get_topic_parameter_name(I);
        const auto topic_name = m_node->get_parameter(full_topic_parameter_name).as_string();

        auto default_qos = rclcpp::QoS(10);
        auto qos_override_options = rclcpp::QosOverridingOptions::with_default_policies();

        const rclcpp::QoS final_qos = rclcpp::detail::declare_qos_parameters(
            qos_override_options,
            m_node,
            full_topic_parameter_name,
            default_qos,
            rclcpp::detail::SubscriptionQosParametersTraits{});

        std::get<I>(m_subscribers).subscribe(m_node, topic_name, final_qos.get_rmw_qos_profile());
    }

    // Normally you could just use a lambda to register the callback and save yourself
    // the hassle of this template function mess, e.g.
    //
    // m_synchronizer->registerCallback(
    //     [this](const typename MsgTypes::ConstSharedPtr &...msgs)
    //     {
    //         this->callback(msgs...);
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
    template <size_t... Is>
    void MessageVisualizerPlugin<Derived, MsgTypes...>::register_callback(std::index_sequence<Is...>)
    {
        constexpr auto placeholders = std::make_tuple(
            std::placeholders::_1, std::placeholders::_2, std::placeholders::_3,
            std::placeholders::_4, std::placeholders::_5, std::placeholders::_6,
            std::placeholders::_7, std::placeholders::_8, std::placeholders::_9);

        m_synchronizer->registerCallback(std::bind(&MessageVisualizerPlugin<Derived, MsgTypes...>::callback, this, std::get<Is>(placeholders)...));
    }

    template <typename Derived, typename... MsgTypes>
    template <size_t... Is>
    void MessageVisualizerPlugin<Derived, MsgTypes...>::parameter_changed_callback_impl(std::index_sequence<Is...>, const rclcpp::Parameter &parameter)
    {
        (
            [&]
            {
                const std::string topic_parameter_name = get_topic_parameter_name(Is);
                const std::string qos_prefix = "qos_overrides." + topic_parameter_name + ".subscription.";

                if (parameter.get_name() == topic_parameter_name || parameter.get_name().rfind(qos_prefix, 0) == 0)
                {
                    initialize_subscriber<Is>();
                }
            }(),
            ...);
    }

    template <typename Derived, typename... MsgTypes>
    template <size_t... Is>
    void MessageVisualizerPlugin<Derived, MsgTypes...>::declare_parameters_impl(std::index_sequence<Is...>)
    {
        (m_node->declare_parameter(get_topic_parameter_name(Is), get_default_topic_name(Is),
                                   rcl_interfaces::msg::ParameterDescriptor()
                                       .set__dynamic_typing(true)
                                       .set__description("The " + Derived::s_topic_parameter_names[Is] + " topic " + get_identifier() + " will subscribe to.")),
         ...);
    }

    template <typename Derived, typename... MsgTypes>
    template <size_t... Is>
    void MessageVisualizerPlugin<Derived, MsgTypes...>::undeclare_parameters_impl(std::index_sequence<Is...>)
    {
        (m_node->undeclare_parameter(get_topic_parameter_name(Is)), ...);
    }

    template <typename Derived, typename... MsgTypes>
    std::string MessageVisualizerPlugin<Derived, MsgTypes...>::get_topic_parameter_name(size_t index) const
    {
        return get_identifier() + "." + Derived::s_topic_parameter_names[index];
    }

    template <typename Derived, typename... MsgTypes>
    std::string MessageVisualizerPlugin<Derived, MsgTypes...>::get_default_topic_name(size_t index) const
    {
        return get_identifier() + "/" + Derived::s_topic_parameter_names[index];
    }
}

namespace sfg_rerun_bridge_core
{
    template <typename Derived, typename MsgType>
    void MessageVisualizerPlugin<Derived, MsgType>::initialize(
        rerun::RecordingStream *recording_stream,
        rclcpp::Node *node,
        rclcpp::ParameterEventHandler *parameter_event_handler,
        tf2_ros::Buffer *tf_buffer,
        const std::string &identifier)
    {
        static_assert(
            Derived::s_topic_parameter_names.size() == 1,
            "The number of topic names in " STRINGIFY(Derived::s_topic_parameter_names) " must match the number of message types.");

        MessageVisualizerPluginBase::initialize(recording_stream, node, parameter_event_handler, tf_buffer, identifier);

        initialize_subscriber();
    }

    template <typename Derived, typename MsgType>
    void MessageVisualizerPlugin<Derived, MsgType>::initialize_subscriber()
    {
        const auto full_topic_parameter_name = get_topic_parameter_name();
        const auto topic_name = m_node->get_parameter(full_topic_parameter_name).as_string();

        auto default_qos = rclcpp::QoS(10);
        auto qos_override_options = rclcpp::QosOverridingOptions::with_default_policies();

        const rclcpp::QoS final_qos = rclcpp::detail::declare_qos_parameters(
            qos_override_options,
            m_node,
            full_topic_parameter_name,
            default_qos,
            rclcpp::detail::SubscriptionQosParametersTraits{});

        m_subscriber = m_node->create_subscription<MsgType>(
            topic_name,
            final_qos,
            std::bind(&MessageVisualizerPlugin<Derived, MsgType>::callback, this, std::placeholders::_1));
    }

    template <typename Derived, typename MsgType>
    void MessageVisualizerPlugin<Derived, MsgType>::parameter_changed_callback(const rclcpp::Parameter &parameter)
    {
        MessageVisualizerPluginBase::parameter_changed_callback(parameter);

        const auto topic_parameter_name = get_topic_parameter_name();
        const auto qos_prefix = "qos_overrides." + topic_parameter_name + ".subscription.";

        if (parameter.get_name() == topic_parameter_name || parameter.get_name().rfind(qos_prefix, 0) == 0)
        {
            initialize_subscriber();
        }
    }

    template <typename Derived, typename MsgType>
    void MessageVisualizerPlugin<Derived, MsgType>::declare_parameters()
    {
        MessageVisualizerPluginBase::declare_parameters();

        m_node->declare_parameter(
            get_topic_parameter_name(),
            get_default_topic_name(),
            rcl_interfaces::msg::ParameterDescriptor()
                .set__dynamic_typing(true)
                .set__description("The " + Derived::s_topic_parameter_names[0] + " topic " + get_identifier() + " will subscribe to."));
    }

    template <typename Derived, typename MsgType>
    void MessageVisualizerPlugin<Derived, MsgType>::undeclare_parameters()
    {
        m_node->undeclare_parameter(get_topic_parameter_name());
        MessageVisualizerPluginBase::undeclare_parameters();
    }

    template <typename Derived, typename MsgType>
    std::string MessageVisualizerPlugin<Derived, MsgType>::get_topic_parameter_name() const
    {
        return get_identifier() + "." + Derived::s_topic_parameter_names[0];
    }

    template <typename Derived, typename MsgType>
    std::string MessageVisualizerPlugin<Derived, MsgType>::get_default_topic_name() const
    {
        return get_identifier() + "/" + Derived::s_topic_parameter_names[0];
    }
}