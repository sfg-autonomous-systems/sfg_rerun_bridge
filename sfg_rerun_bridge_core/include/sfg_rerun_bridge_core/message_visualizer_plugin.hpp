#pragma once

#include <message_filters/sync_policies/approximate_time.hpp>
#include <message_filters/synchronizer.hpp>
#include <rclcpp/rclcpp.hpp>
#include <rerun.hpp>

#include "sfg_rerun_bridge_core/visualizer_plugin_base.hpp"

namespace sfg_rerun_bridge_core
{
    template <typename Derived, typename... MsgTypes>
    class MessageVisualizerPlugin : public VisualizerPluginBase
    {
    public:
        MessageVisualizerPlugin();

    protected:
        struct TopicInfo
        {
            std::string m_parameter_name;
            rclcpp::ReliabilityPolicy m_reliability = rclcpp::ReliabilityPolicy::Reliable;
            rclcpp::DurabilityPolicy m_durability = rclcpp::DurabilityPolicy::Volatile;
            rclcpp::HistoryPolicy m_history = rclcpp::HistoryPolicy::KeepLast;
            std::int64_t m_history_size = 10;
        };

    private:
        using MsgTypesTuple = typename std::tuple<MsgTypes...>;
        // An alias template, so that it is only evaluated where it is used: 'Derived' is still
        // incomplete when this class is instantiated, and single message plugins have no create_sync_policy().
        template <typename DeferredDerived = Derived>
        using Synchronizer = message_filters::Synchronizer<decltype(DeferredDerived::create_sync_policy(0))>;

        struct SingleSubscriberStorage
        {
            using MsgType = typename std::tuple_element<0, MsgTypesTuple>::type;
            std::tuple<typename rclcpp::Subscription<MsgType>::SharedPtr> m_subscribers;
        };

        // We use plain rclcpp subscriptions that feed the synchronizer instead of
        // message_filters::Subscriber, because message_filters::Subscriber internally
        // captures a raw 'this' in its subscription callback, which we cannot guard.
        struct MultiSubscriberStorage
        {
            using TypeErasedUniquePtr = std::unique_ptr<void, std::function<void(void *)>>;
            std::tuple<typename rclcpp::Subscription<MsgTypes>::SharedPtr...> m_subscribers;
            TypeErasedUniquePtr m_synchronizer;
        };

        struct QoSOverrideOptions
        {
            rcl_interfaces::msg::ParameterDescriptor m_parameter_descriptor;
            std::function<rclcpp::ParameterValue(const TopicInfo &)> m_get_default_value;
        };

        void initialize_internal() override;

        template <size_t... Indices>
        void declare_parameters(std::index_sequence<Indices...>);

        template <size_t... Indices>
        void initialize_synchronizer(std::index_sequence<Indices...>);

        template <size_t... Indices>
        void initialize_subscribers(std::index_sequence<Indices...>);

        template <size_t Index>
        void initialize_subscriber();

        template <typename... Args>
        void invoke_callback(Args &&...args);

        static constexpr auto s_max_supported_msg_types = 9;
        static constexpr auto s_is_single_message = (sizeof...(MsgTypes) == 1);
        static const std::unordered_map<rclcpp::QosPolicyKind, QoSOverrideOptions> s_qos_override_options;

        std::conditional_t<s_is_single_message, SingleSubscriberStorage, MultiSubscriberStorage> m_storage;
        std::array<std::string, sizeof...(MsgTypes)> m_topic_names;
        std::array<rclcpp::QoS, sizeof...(MsgTypes)> m_qos;
        std::mutex m_message_mutex;
    };
}

#include "sfg_rerun_bridge_core/message_visualizer_plugin.tpp"