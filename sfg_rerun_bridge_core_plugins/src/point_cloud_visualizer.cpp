#include "sfg_rerun_bridge_core_plugins/point_cloud_visualizer.hpp"

#include <rerun/archetypes/clear.hpp>
#include <sensor_msgs/point_cloud2_iterator.hpp>

namespace sfg_rerun_bridge_core_plugins
{
    void PointCloudVisualizer::callback(const sensor_msgs::msg::PointCloud2::ConstSharedPtr &msg)
    {
        std::vector<rerun::Position3D> positions;
        positions.reserve(msg->width * msg->height);
        sensor_msgs::PointCloud2ConstIterator<float> iter_x(*msg, "x"), iter_y(*msg, "y"), iter_z(*msg, "z");

        while (iter_x != iter_x.end())
        {
            positions.push_back({*iter_x, *iter_y, *iter_z});
            ++iter_x, ++iter_y, ++iter_z;
        }

        log_timestamp(msg->header.stamp.sec, msg->header.stamp.nanosec);
        log(get_entity_base_path(), get_transform(msg->header.stamp.sec, msg->header.stamp.nanosec, msg->header.frame_id), rerun::Points3D(std::move(positions)));
    }

    void PointCloudVisualizer::clear()
    {
        log_timestamp();
        log(get_entity_base_path(), rerun::Clear::FLAT);
    }
}

#include <pluginlib/class_list_macros.hpp>

PLUGINLIB_EXPORT_CLASS(sfg_rerun_bridge_core_plugins::PointCloudVisualizer, sfg_rerun_bridge_core::VisualizerPluginBase)