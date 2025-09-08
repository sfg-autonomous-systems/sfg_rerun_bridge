#pragma once

#include <rclcpp/rclcpp.hpp>
#include <rerun.hpp>
#include <tf2_ros/buffer.h>
#include <tf2_ros/transform_listener.h>

#include "sfg_rerun_bridge_core/message_visualizer.hpp"

namespace sfg_rerun_bridge
{
    class RerunBridge : public rclcpp::Node
    {
    public:
        RerunBridge(const rclcpp::NodeOptions &options);

    private:
        rerun::RecordingStream m_recording_stream;
        std::map<std::string, std::unique_ptr<sfg_rerun_bridge_core::MessageVisualizer>> m_message_visualizers;

        rclcpp::ParameterEventHandler m_parameter_event_handler;
        tf2_ros::Buffer m_tf_buffer;
        tf2_ros::TransformListener m_tf_listener;
    };
}