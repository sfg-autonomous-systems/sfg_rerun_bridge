#pragma once

#include "sfg_rerun_bridge_core/message_visualizer_factory.hpp"
#include "sfg_utils/cpp_utils.hpp"

namespace sfg_rerun_bridge_core
{
    template <typename MessageVisualizerType>
    std::unique_ptr<MessageVisualizer> MessageVisualizerFactory::create(
        rerun::RecordingStream *recording_stream,
        rclcpp::Node *node,
        rclcpp::ParameterEventHandler *parameter_event_handler,
        tf2_ros::Buffer *tf_buffer,
        const std::string &identifier) const
    {
        return create(
            sfg_utils::get_type_name<MessageVisualizerType>(),
            recording_stream,
            node,
            parameter_event_handler,
            tf_buffer,
            identifier);
    }
}