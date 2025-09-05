#include "sfg_rerun_bridge/message_visualizers/message_visualizer_base.hpp"

namespace sfg_rerun_bridge::message_visualizers
{
    MessageVisualizerBase::MessageVisualizerBase(
        rerun::RecordingStream &recording_stream,
        rclcpp::Node &node,
        tf2_ros::Buffer *tf_buffer,
        const std::string &ns) : m_recording_stream(recording_stream),
                                 m_node(node),
                                 m_tf_buffer(tf_buffer),
                                 m_namespace(ns),
                                 m_parameter_event_handler(std::make_unique<rclcpp::ParameterEventHandler>(&m_node))
    {
    }

    void MessageVisualizerBase::parameter_changed_callback(const rclcpp::Parameter &parameter)
    {
        (void)parameter;
    }

    void MessageVisualizerBase::declare_parameters() {}

    void MessageVisualizerBase::undeclare_parameters() {}

    void MessageVisualizerBase::set_timestamp(std::int32_t seconds, std::uint32_t nanosecs)
    {
        m_recording_stream.set_time_timestamp("timestamp", std::chrono::time_point<std::chrono::nanoseconds>(std::chrono::seconds(seconds) + std::chrono::nanoseconds(nanosecs)));
    }
}