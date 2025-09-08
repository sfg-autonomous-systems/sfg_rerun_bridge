#pragma once

#include "sfg_rerun_bridge_core/message_visualizer_plugin.hpp"

#define STRINGIFY(x) #x

namespace sfg_rerun_bridge_core
{
    template <typename Derived, typename... MsgTypes>
    MessageVisualizerPlugin<Derived, MsgTypes...>::MessageVisualizerPlugin(
        rerun::RecordingStream &recording_stream,
        rclcpp::Node &node,
        tf2_ros::Buffer *tf_buffer,
        const std::string &name) : MessageVisualizerPluginBase(recording_stream, node, tf_buffer, name)
    {
        static_assert(
            Derived::s_topic_parameter_names.size() == sizeof...(MsgTypes),
            "The number of topic names in " STRINGIFY(Derived::s_topic_parameter_names) " must match the number of message types.");

        if (sizeof...(MsgTypes) > 9)
        {
            throw std::invalid_argument("A maximum of 9 message types is supported.");
        }

        size_t queue_size = node.declare_parameter(name + ".queue_size", 10);

        m_synchronizer = std::apply(
            [&](auto &...subscribers)
            {
                return std::make_shared<Synchronizer>(SyncPolicy(queue_size), subscribers...);
            },
            m_subscribers);
        register_callback(std::index_sequence_for<MsgTypes...>{});
    }

    template <typename Derived, typename... MsgTypes>
    void MessageVisualizerPlugin<Derived, MsgTypes...>::parameter_changed_callback(const rclcpp::Parameter &parameter)
    {
        parameter_changed_callback_impl(std::index_sequence_for<MsgTypes...>{}, parameter);
    }

    template <typename Derived, typename... MsgTypes>
    void MessageVisualizerPlugin<Derived, MsgTypes...>::declare_parameters()
    {
        declare_parameters_impl(std::index_sequence_for<MsgTypes...>{});
    }

    template <typename Derived, typename... MsgTypes>
    void MessageVisualizerPlugin<Derived, MsgTypes...>::undeclare_parameters()
    {
        undeclare_parameters_impl(std::index_sequence_for<MsgTypes...>{});
    }

    template <typename Derived, typename... MsgTypes>
    void MessageVisualizerPlugin<Derived, MsgTypes...>::initialize_subscribers()
    {
        initialize_subscribers_impl(std::index_sequence_for<MsgTypes...>{});
    }

    // We use std::index_sequence to unpack the parameter packs for both the subscribers
    // tuple and the placeholders tuple. This allows us to programmatically bind
    // the synchronizer's callback to our class method for a variable number of topics.
    template <typename Derived, typename... MsgTypes>
    template <size_t... Is>
    void MessageVisualizerPlugin<Derived, MsgTypes...>::initialize_subscribers_impl(std::index_sequence<Is...>)
    {
        (std::get<message_filters::Subscriber<MsgTypes>>(m_subscribers).subscribe(m_node, m_node->get_parameter(get_full_topic_parameter_name(Is)).as_string(), rmw_qos_profile_system_default), ...);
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
        ((parameter.get_name() == get_full_topic_parameter_name(Is) ? std::get<Is>(m_subscribers).subscribe(m_node, parameter.as_string()) : void()), ...);
    }

    template <typename Derived, typename... MsgTypes>
    template <size_t... Is>
    void MessageVisualizerPlugin<Derived, MsgTypes...>::declare_parameters_impl(std::index_sequence<Is...>)
    {
        rcl_interfaces::msg::ParameterDescriptor parameter_description;
        parameter_description.dynamic_typing = true;
        (m_node->declare_parameter(get_full_topic_parameter_name(Is), get_default_topic_name(Is), parameter_description), ...);
    }

    template <typename Derived, typename... MsgTypes>
    template <size_t... Is>
    void MessageVisualizerPlugin<Derived, MsgTypes...>::undeclare_parameters_impl(std::index_sequence<Is...>)
    {
        (m_node->undeclare_parameter(get_full_topic_parameter_name(Is)), ...);
    }

    template <typename Derived, typename... MsgTypes>
    std::string MessageVisualizerPlugin<Derived, MsgTypes...>::get_full_topic_parameter_name(size_t index) const
    {
        return m_name + "." + Derived::s_topic_parameter_names[index];
    }

    template <typename Derived, typename... MsgTypes>
    std::string MessageVisualizerPlugin<Derived, MsgTypes...>::get_default_topic_name(size_t index) const
    {
        return m_name + "/" + Derived::s_topic_parameter_names[index];
    }
}

namespace sfg_rerun_bridge_core
{
    template <typename Derived, typename MsgType>
    MessageVisualizerPlugin<Derived, MsgType>::MessageVisualizerPlugin(
        rerun::RecordingStream &recording_stream,
        rclcpp::Node &node,
        tf2_ros::Buffer *tf_buffer,
        const std::string &name) : MessageVisualizerPluginBase(recording_stream, node, tf_buffer, name)
    {
        static_assert(
            Derived::s_topic_parameter_names.size() == 1,
            "The number of topic names in " STRINGIFY(Derived::s_topic_parameter_names) " must match the number of message types.");
    }

    template <typename Derived, typename MsgType>
    void MessageVisualizerPlugin<Derived, MsgType>::parameter_changed_callback(const rclcpp::Parameter &parameter)
    {
        if (parameter.get_name() == get_full_topic_parameter_name(0))
        {
            // There is no way to change the topic of an existing subscription,
            // so we have to recreate it.
            //
            // By the way, I'm perfectly aware that we are creating subscriptions,
            // not subscribers but for some reason I decided to always name
            // my subscriptions "subscribers" in this code base...
            m_subscriber = m_node->create_subscription<MsgType>(
                parameter.as_string(),
                rclcpp::SystemDefaultsQoS(),
                std::bind(&MessageVisualizerPlugin<Derived, MsgType>::callback, this, std::placeholders::_1));
        }
    }

    template <typename Derived, typename MsgType>
    void MessageVisualizerPlugin<Derived, MsgType>::declare_parameters()
    {
        rcl_interfaces::msg::ParameterDescriptor parameter_description;
        parameter_description.dynamic_typing = true;
        m_node->declare_parameter(
            get_full_topic_parameter_name(0),
            get_default_topic_name(0),
            parameter_description);
    }

    template <typename Derived, typename MsgType>
    void MessageVisualizerPlugin<Derived, MsgType>::undeclare_parameters()
    {
        m_node->undeclare_parameter(get_full_topic_parameter_name(0));
    }

    template <typename Derived, typename MsgType>
    void MessageVisualizerPlugin<Derived, MsgType>::initialize_subscribers()
    {
        m_subscriber = m_node->create_subscription<MsgType>(
            m_node->get_parameter(get_full_topic_parameter_name(0)).as_string(),
            rclcpp::SystemDefaultsQoS(),
            std::bind(&MessageVisualizerPlugin<Derived, MsgType>::callback, this, std::placeholders::_1));
    }

    template <typename Derived, typename MsgType>
    std::string MessageVisualizerPlugin<Derived, MsgType>::get_full_topic_parameter_name(size_t index) const
    {
        return m_name + "." + Derived::s_topic_parameter_names[index];
    }

    template <typename Derived, typename MsgType>
    std::string MessageVisualizerPlugin<Derived, MsgType>::get_default_topic_name(size_t index) const
    {
        return m_name + "/" + Derived::s_topic_parameter_names[index];
    }
}