#include "sfg_rerun_bridge_core/rerun_visualizer.hpp"

#include "sfg_rerun_bridge_core/rerun_visualizer_factory.hpp"

#include <rerun/archetypes/clear.hpp>

namespace sfg_rerun_bridge_core
{
    RerunVisualizer::RerunVisualizer(
        pluginlib::UniquePtr<RerunVisualizerPluginBase> implementation,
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

    RerunVisualizer::~RerunVisualizer()
    {
        m_implementation->cleanup();
    }

    void RerunVisualizer::clear(bool recursive)
    {
        m_implementation->clear(recursive);
    }
}