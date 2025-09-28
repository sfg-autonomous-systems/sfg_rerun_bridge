#pragma once

#include <rclcpp/rclcpp.hpp>
#include <rerun.hpp>
#include <tf2_ros/buffer.h>

namespace sfg_rerun_bridge_core
{
    struct VisualizerPluginContext
    {
        rerun::RecordingStream *m_recording_stream;
        rclcpp::Node *m_node;
        rclcpp::ParameterEventHandler *m_parameter_event_handler;
        tf2_ros::Buffer *m_tf_buffer;
        rclcpp::SubscriptionOptions *m_subscription_options;
    };
}