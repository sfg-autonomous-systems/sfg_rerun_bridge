#pragma once

#include <rclcpp/rclcpp.hpp>
#include <rerun.hpp>

namespace sfg_rerun_bridge_core
{
    struct VisualizerPluginContext
    {
        rerun::RecordingStream *m_recording_stream;
        rclcpp::Node *m_node;
        rclcpp::ParameterEventHandler *m_parameter_event_handler;
    };
}
