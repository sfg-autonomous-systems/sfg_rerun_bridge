#pragma once

#include <pluginlib/class_loader.hpp>

#include "sfg_rerun_bridge_core/message_visualizer.hpp"

namespace sfg_rerun_bridge_core
{
    class MessageVisualizerFactory
    {
    public:
        static MessageVisualizerFactory &instance();

        MessageVisualizerFactory();

        template <typename MessageVisualizerType>
        std::unique_ptr<MessageVisualizer> create(
            rerun::RecordingStream *recording_stream,
            rclcpp::Node *node,
            rclcpp::ParameterEventHandler *parameter_event_handler,
            tf2_ros::Buffer *tf_buffer,
            const std::string &identifier) const;

        std::unique_ptr<MessageVisualizer> create(
            const std::string &plugin_name,
            rerun::RecordingStream *recording_stream,
            rclcpp::Node *node,
            rclcpp::ParameterEventHandler *parameter_event_handler,
            tf2_ros::Buffer *tf_buffer,
            const std::string &identifier) const;

    private:
        std::unique_ptr<pluginlib::ClassLoader<MessageVisualizerPluginBase>> m_plugin_loader;
    };
}

#include "sfg_rerun_bridge_core/message_visualizer_factory.tpp"