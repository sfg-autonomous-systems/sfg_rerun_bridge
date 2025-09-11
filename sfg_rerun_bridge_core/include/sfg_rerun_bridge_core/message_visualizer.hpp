#pragma once

#include <pluginlib/class_loader.hpp>
#include <rclcpp/rclcpp.hpp>
#include <rerun.hpp>

#include "sfg_rerun_bridge_core/message_visualizer_plugin_base.hpp"

namespace sfg_rerun_bridge_core
{
    class MessageVisualizerFactory;

    class MessageVisualizer
    {
        friend class MessageVisualizerFactory;

    public:
        ~MessageVisualizer();
        void clear(bool recursive = true);

    private:
        MessageVisualizer(
            pluginlib::UniquePtr<MessageVisualizerPluginBase> implementation,
            rerun::RecordingStream *recording_stream,
            rclcpp::Node *node,
            rclcpp::ParameterEventHandler *parameter_event_handler,
            tf2_ros::Buffer *tf_buffer,
            const std::string &identifier,
            const std::map<std::string, rclcpp::ParameterValue> &initial_parameters);

        pluginlib::UniquePtr<MessageVisualizerPluginBase> m_implementation;
    };
}