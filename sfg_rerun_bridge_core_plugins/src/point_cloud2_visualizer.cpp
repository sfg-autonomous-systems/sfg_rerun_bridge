#include "sfg_rerun_bridge_core_plugins/point_cloud2_visualizer.hpp"

#include <rerun/archetypes/clear.hpp>
#include <sensor_msgs/point_cloud2_iterator.hpp>

namespace sfg_rerun_bridge_core_plugins
{
    void PointCloud2Visualizer::callback(const sensor_msgs::msg::PointCloud2::ConstSharedPtr &msg)
    {
        std::vector<rerun::Position3D> points;
        points.reserve(msg->width * msg->height);
        sensor_msgs::PointCloud2ConstIterator<float> iter_x(*msg, "x"), iter_y(*msg, "y"), iter_z(*msg, "z");

        while (iter_x != iter_x.end())
        {
            points.push_back({*iter_x, *iter_y, *iter_z});
            ++iter_x, ++iter_y, ++iter_z;
        }

        rerun_log_timestamp(msg->header.stamp.sec, msg->header.stamp.nanosec);
        rerun_log(get_entity_base_path(), rerun_get_transform(msg->header.stamp.sec, msg->header.stamp.nanosec, msg->header.frame_id), rerun::Points3D(std::move(points)));
    }

    void PointCloud2Visualizer::clear(bool recursive)
    {
        rerun_log(get_entity_base_path(), rerun::archetypes::Clear(recursive));
    }
}

#include <pluginlib/class_list_macros.hpp>

PLUGINLIB_EXPORT_CLASS(sfg_rerun_bridge_core_plugins::PointCloud2Visualizer, sfg_rerun_bridge_core::VisualizerPluginBase)