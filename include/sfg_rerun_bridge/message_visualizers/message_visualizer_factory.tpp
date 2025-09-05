#pragma once

#include "sfg_rerun_bridge/message_visualizers/message_visualizer_factory.hpp"

namespace sfg_rerun_bridge::message_visualizers
{
    template <typename MessageVisualizerType>
    std::unique_ptr<MessageVisualizerHandle> MessageVisualizerFactory::create(
        rerun::RecordingStream &stream,
        rclcpp::Node &node,
        tf2_ros::Buffer *tf_buffer,
        const std::vector<std::string> &topic_names,
        const rclcpp::QoS &qos) const
    {
        return create(
            sfg_utils::get_type_name<MessageVisualizerType>(),
            stream,
            node,
            tf_buffer,
            topic_names,
            qos);
    }
}