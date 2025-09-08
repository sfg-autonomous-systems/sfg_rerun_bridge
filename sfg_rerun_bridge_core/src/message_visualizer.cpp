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
        const std::string &name)
        : m_implementation(std::move(implementation))
    {
        m_implementation->initialize(recording_stream, node, parameter_event_handler, tf_buffer, name);
        m_implementation->declare_parameters();
        m_implementation->initialize_subscribers();
    }

    MessageVisualizer::~MessageVisualizer()
    {
        m_implementation->clear();
        m_implementation->undeclare_parameters();
    }

    void MessageVisualizer::clear(bool recursive)
    {
        m_implementation->clear(recursive);
    }
}