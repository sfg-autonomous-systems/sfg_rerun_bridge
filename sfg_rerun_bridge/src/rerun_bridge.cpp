#include "sfg_rerun_bridge/rerun_bridge.hpp"

#include "sfg_rerun_bridge_core/message_visualizer_factory.hpp"

namespace sfg_rerun_bridge
{
    RerunBridge::RerunBridge(const rclcpp::NodeOptions &options) : Node("rerun_bridge", options),
                                                                   m_recording_stream("rerun_bridge"),
                                                                   m_parameter_event_handler(this),
                                                                   m_tf_buffer(this->get_clock()),
                                                                   m_tf_listener(m_tf_buffer)
    {
        // Declare and retrieve ROS parameters.
        if (declare_parameter("spawn_viewer", true))
        {
            m_recording_stream.spawn().exit_on_failure();
        }

        m_message_visualizers["a"] = sfg_rerun_bridge_core::MessageVisualizerFactory::instance().create(
            "sfg_rerun_bridge_plugins::PointCloud2Visualizer",
            &m_recording_stream,
            this,
            &m_parameter_event_handler,
            &m_tf_buffer,
            "a");
    }
}