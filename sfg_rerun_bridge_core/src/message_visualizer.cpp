#include "sfg_rerun_bridge_core/message_visualizer.hpp"

#include "sfg_rerun_bridge_core/message_visualizer_factory.hpp"

#include <rerun/archetypes/clear.hpp>

namespace sfg_rerun_bridge_core
{
    MessageVisualizer::MessageVisualizer(
        pluginlib::UniquePtr<MessageVisualizerPluginBase> implementation,
        rerun::RecordingStream *recording_stream,
        rclcpp::Node *node,
        rclcpp::ParameterEventHandler *parameter_event_handler,
        tf2_ros::Buffer *tf_buffer,
        const std::string &identifier,
        const std::map<std::string, rclcpp::ParameterValue> &initial_parameters = {})
        : m_implementation(std::move(implementation))
    {
        m_implementation->initialize(
            recording_stream,
            node,
            parameter_event_handler,
            tf_buffer,
            identifier,
            initial_parameters);
    }

    MessageVisualizer::~MessageVisualizer()
    {
        m_implementation->cleanup();
    }

    void MessageVisualizer::clear(bool recursive)
    {
        m_implementation->clear(recursive);
    }
}