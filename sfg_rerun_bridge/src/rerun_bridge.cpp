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
        auto spawn_viewer = declare_parameter(
            "spawn_viewer",
            true,
            rcl_interfaces::msg::ParameterDescriptor()
                .set__description("Whether to spawn a Rerun viewer automatically."));

        auto rerun_port = declare_parameter(
            "rerun_port",
            0,
            rcl_interfaces::msg::ParameterDescriptor()
                .set__description("The listening port used by the Rerun viewer."));

        if (spawn_viewer)
        {
            rerun::SpawnOptions spawn_options;
            spawn_options.port = rerun_port > 0 ? rerun_port : spawn_options.port;
            m_recording_stream.spawn(spawn_options).exit_on_failure();
        }

        m_message_visualizers["a"] = sfg_rerun_bridge_core::MessageVisualizerFactory::create(
            "sfg_rerun_bridge_plugins::PointCloud2Visualizer",
            &m_recording_stream,
            this,
            &m_parameter_event_handler,
            &m_tf_buffer,
            "a",
            {{"tf.reference_frame_id", rclcpp::ParameterValue("sfg_go2_01/base")},
             {"entity_base_path", rclcpp::ParameterValue("global.sfg_go2_01.lidar_back.point_cloud")},
             {"topics.point_cloud.name", rclcpp::ParameterValue("/global/sfg_go2_01/lidar_back/point_cloud")},
             {"topics.point_cloud.reliability", rclcpp::ParameterValue("best_effort")}});
    }
}