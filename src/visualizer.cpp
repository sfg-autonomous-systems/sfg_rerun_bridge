#include "sfg_rerun_bridge/visualizer.hpp"

namespace sfg_rerun_bridge
{
    Visualizer::Visualizer(const rclcpp::NodeOptions &options) : Node("visualizer", options), m_recording_stream("visualizer")
    {
        // Declare and retrieve ROS parameters.
        if (declare_parameter("spawn_viewer", true))
        {
            m_recording_stream.spawn().exit_on_failure();
        }

        // Just for forcing the compiler to generate the template code.
        auto point_cloud_visualizer = message_visualizers::MessageVisualizerHandle(
            m_recording_stream,
            *this,
            {{"/points", "sensor_msgs/msg/PointCloud2"}},
            rclcpp::SensorDataQoS());

        auto camera_visualizer = message_visualizers::MessageVisualizerHandle(
            m_recording_stream,
            *this,
            {{"/camera_info", "sensor_msgs/msg/CameraInfo"}, {"/image", "sensor_msgs/msg/Image"}},
            rclcpp::SensorDataQoS());
    }
}