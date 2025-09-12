#pragma once

#include <pluginlib/class_loader.hpp>
#include <rclcpp/rclcpp.hpp>
#include <rerun.hpp>

#include "sfg_rerun_bridge_core/rerun_visualizer_plugin_base.hpp"

namespace sfg_rerun_bridge_core
{
    class RerunVisualizerFactory;

    class RerunVisualizer
    {
        friend class RerunVisualizerFactory;

    public:
        ~RerunVisualizer();
        void clear(bool recursive = true);

    private:
        RerunVisualizer(
            pluginlib::UniquePtr<RerunVisualizerPluginBase> implementation,
            rerun::RecordingStream *recording_stream,
            rclcpp::Node *node,
            rclcpp::ParameterEventHandler *parameter_event_handler,
            tf2_ros::Buffer *tf_buffer,
            const std::string &identifier,
            const std::map<std::string, rclcpp::ParameterValue> &initial_parameters);

        pluginlib::UniquePtr<RerunVisualizerPluginBase> m_implementation;
    };
}