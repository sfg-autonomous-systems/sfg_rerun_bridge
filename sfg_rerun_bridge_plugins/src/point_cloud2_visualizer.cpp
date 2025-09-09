#include "sfg_rerun_bridge_plugins/point_cloud2_visualizer.hpp"

#include <rerun/archetypes/clear.hpp>
#include <sensor_msgs/point_cloud2_iterator.hpp>

namespace sfg_rerun_bridge_plugins
{
    void PointCloud2Visualizer::callback(const sensor_msgs::msg::PointCloud2::ConstSharedPtr &msg)
    {
        RCLCPP_DEBUG(m_node->get_logger(), "Received PointCloud2 message");

        try
        {
            std::vector<rerun::Position3D> points;
            points.reserve(msg->width * msg->height);

            sensor_msgs::PointCloud2ConstIterator<float> iter_x(*msg, "x");
            sensor_msgs::PointCloud2ConstIterator<float> iter_y(*msg, "y");
            sensor_msgs::PointCloud2ConstIterator<float> iter_z(*msg, "z");

            while (iter_x != iter_x.end())
            {
                points.push_back({*iter_x, *iter_y, *iter_z});
                ++iter_x;
                ++iter_y;
                ++iter_z;
            }

            log_timestamp(msg->header.stamp.sec, msg->header.stamp.nanosec);
            log_transform(msg->header.stamp.sec, msg->header.stamp.nanosec, msg->header.frame_id);

            m_recording_stream->log(get_entity_path(), rerun::Points3D(std::move(points)));
        }
        catch (const std::exception &exception)
        {
            RCLCPP_WARN(m_node->get_logger(), "Error processing PointCloud2: %s", exception.what());
        }
    }

    void PointCloud2Visualizer::clear(bool recursive)
    {
        m_recording_stream->log(get_entity_path(), rerun::archetypes::Clear(recursive));
    }
}

#include <pluginlib/class_list_macros.hpp>

PLUGINLIB_EXPORT_CLASS(sfg_rerun_bridge_plugins::PointCloud2Visualizer, sfg_rerun_bridge_core::MessageVisualizerPluginBase)