#include "sfg_rerun_bridge/visualizer.hpp"

#include <tf2_ros/buffer.h>
#include <tf2_ros/transform_listener.h>

#include "sfg_rerun_bridge/message_visualizers/message_visualizer_factory.hpp"
#include "sfg_rerun_bridge/message_visualizers/plugins/point_cloud2_visualizer.hpp"

namespace sfg_rerun_bridge
{
    Visualizer::Visualizer(const rclcpp::NodeOptions &options) : Node("visualizer", options), m_recording_stream("visualizer")
    {
        // Declare and retrieve ROS parameters.
        if (declare_parameter("spawn_viewer", true))
        {
            m_recording_stream.spawn().exit_on_failure();
        }

        auto tf_buffer = std::make_shared<tf2_ros::Buffer>(this->get_clock());
        auto tf_listener = std::make_shared<tf2_ros::TransformListener>(*tf_buffer);

        m_message_visualizers["a"] = message_visualizers::MessageVisualizerFactory::instance().create<message_visualizers::plugins::PointCloud2Visualizer>(
            m_recording_stream,
            *this,
            tf_buffer.get(),
            "a");

        m_message_visualizers["b"] = message_visualizers::MessageVisualizerFactory::instance().create(
            "sfg_rerun_bridge::message_visualizers::plugins::CameraVisualizer",
            m_recording_stream,
            *this,
            tf_buffer.get(),
            "b");
    }
}