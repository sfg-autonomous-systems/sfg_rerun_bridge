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
    public:
        using MsgTypesTuple = std::tuple<MsgTypes...>;

        MessageVisualizerPlugin(
            rerun::RecordingStream &recording_stream,
            rclcpp::Node &node,
            tf2_ros::Buffer *tf_buffer,
            const std::string &name);

    protected:
        using SyncPolicy = message_filters::sync_policies::ApproximateTime<MsgTypes...>;
        using Synchronizer = message_filters::Synchronizer<SyncPolicy>;

        void parameter_changed_callback(const rclcpp::Parameter &parameter) override;
        void declare_parameters() override;
        void undeclare_parameters() override;

        virtual void callback(const typename MsgTypes::ConstSharedPtr &...msgs) = 0;

        std::tuple<message_filters::Subscriber<MsgTypes>...> m_subscribers;
        std::shared_ptr<Synchronizer> m_synchronizer;

    private:
        void initialize_subscribers() override;

        template <size_t... Is>
        void initialize_subscribers_impl(std::index_sequence<Is...>);

        template <size_t... Is>
        void register_callback(std::index_sequence<Is...>);

        template <size_t... Is>
        void parameter_changed_callback_impl(std::index_sequence<Is...>, const rclcpp::Parameter &parameter);

        template <size_t... Is>
        void declare_parameters_impl(std::index_sequence<Is...>);

        template <size_t... Is>
        void undeclare_parameters_impl(std::index_sequence<Is...>);

        std::string get_full_topic_parameter_name(size_t index) const;
        std::string get_default_topic_name(size_t index) const;
    };
}

namespace sfg_rerun_bridge_core
{
    template <typename Derived, typename MsgType>
    class MessageVisualizerPlugin<Derived, MsgType> : public MessageVisualizerPluginBase
    {
    public:
        using MsgTypesTuple = std::tuple<MsgType>;

        MessageVisualizerPlugin(
            rerun::RecordingStream &recording_stream,
            rclcpp::Node &node,
            tf2_ros::Buffer *tf_buffer,
            const std::string &name);

    protected:
        void parameter_changed_callback(const rclcpp::Parameter &parameter) override;
        void declare_parameters() override;
        void undeclare_parameters() override;

        virtual void callback(const typename MsgType::ConstSharedPtr &msg) = 0;

        typename rclcpp::Subscription<MsgType>::SharedPtr m_subscriber;

    private:
        void initialize_subscribers() override;

        std::string get_full_topic_parameter_name(size_t index) const;
        std::string get_default_topic_name(size_t index) const;
    };
}

#include "sfg_rerun_bridge_core/message_visualizer_plugin.tpp"