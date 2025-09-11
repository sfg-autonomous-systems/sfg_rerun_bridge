#pragma once

#include <message_filters/subscriber.h>
#include <message_filters/synchronizer.h>
#include <message_filters/sync_policies/approximate_time.h>
#include <rclcpp/rclcpp.hpp>
#include <rerun.hpp>

#include "sfg_rerun_bridge_core/message_visualizer_plugin_base.hpp"

namespace sfg_rerun_bridge_core
{
    template <typename Derived, typename... MsgTypes>
    class MessageVisualizerPlugin : public MessageVisualizerPluginBase
    {
    protected:
        virtual void callback(const typename MsgTypes::ConstSharedPtr &...msgs) = 0;
        virtual void declare_plugin_parameters();

        template <typename ValueType, typename MemberType>
        auto declare_plugin_parameter(const std::string &name, const std::string &description, const ValueType &default_value, MemberType Derived::*member);

    private:
        using MsgTypesTuple = typename std::tuple<MsgTypes...>;

        struct SingleSubscriberStorage
        {
            using MsgType = typename std::tuple_element<0, MsgTypesTuple>::type;
            std::tuple<typename rclcpp::Subscription<MsgType>::SharedPtr> m_subscribers;
        };

        struct MultiSubscriberStorage
        {
            using SyncPolicy = message_filters::sync_policies::ApproximateTime<MsgTypes...>;
            using Synchronizer = message_filters::Synchronizer<SyncPolicy>;
            std::tuple<message_filters::Subscriber<MsgTypes>...> m_subscribers;
            std::shared_ptr<Synchronizer> m_synchronizer;
        };

        void initialize(
            rerun::RecordingStream *recording_stream,
            rclcpp::Node *node,
            rclcpp::ParameterEventHandler *parameter_event_handler,
            tf2_ros::Buffer *tf_buffer,
            const std::string &identifier,
            const std::map<std::string, rclcpp::ParameterValue> &initial_parameters = {}) override final;
        void cleanup() override final;
        void declare_parameters() override final;
        void parameter_changed_callback(const rclcpp::Parameter &parameter) override final;

        template <typename... Args>
        void invoke_callback(Args &&...args);

        std::string get_topic_parameter_sub_namespace(size_t index) const;
        std::string get_default_topic_name(size_t index) const;
        rclcpp::QoS get_qos(size_t index) const;

        void declare_qos_parameters(size_t index);

        template <size_t... Indices>
        void parameter_changed_callback_impl(std::index_sequence<Indices...>, const rclcpp::Parameter &parameter);

        template <size_t... Indices>
        void initialize_subscribers(std::index_sequence<Indices...>);

        template <size_t Index>
        void initialize_subscriber();

        template <size_t... Indices>
        void register_callback(std::index_sequence<Indices...>);

        template <size_t... Indices>
        void declare_parameters_impl(std::index_sequence<Indices...>);

        static constexpr auto s_max_supported_msg_types = 9;
        static constexpr auto s_topic_name_parameter_name_suffix = "name";
        static constexpr auto s_plugin_parameters_sub_namespace = ".plugin.";
        static constexpr auto s_qos_override_options = {rclcpp::QosPolicyKind::Reliability, rclcpp::QosPolicyKind::Durability, rclcpp::QosPolicyKind::History, rclcpp::QosPolicyKind::Depth};
        static constexpr auto s_is_single_message = (sizeof...(MsgTypes) == 1);

        std::conditional_t<s_is_single_message, SingleSubscriberStorage, MultiSubscriberStorage> m_storage;
        std::map<std::string, std::function<void(const rclcpp::Parameter &)>> m_plugin_parameter_updaters;
    };
}

#include "sfg_rerun_bridge_core/message_visualizer_plugin.tpp"