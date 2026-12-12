#include "sfg_rerun_bridge_core_plugins/point_cloud_visualizer.hpp"

#include <cmath>
#include <sensor_msgs/point_cloud2_iterator.hpp>
#include <stdexcept>
#include <string>

namespace sfg_rerun_bridge_core_plugins
{
    void PointCloudVisualizer::callback(const sensor_msgs::msg::PointCloud2::ConstSharedPtr &msg)
    {
        const auto point_count = static_cast<std::size_t>(msg->width) * msg->height;

        // The iterators below ignore 'row_step', so they would read garbage or run past the end of the data if the rows are padded.
        if (msg->data.size() != point_count * msg->point_step)
        {
            throw std::runtime_error(
                "Only point clouds without row padding are supported (" +
                std::to_string(msg->width) + "x" + std::to_string(msg->height) +
                ", point step " + std::to_string(msg->point_step) +
                ", row step " + std::to_string(msg->row_step) +
                ", " + std::to_string(msg->data.size()) + " bytes).");
        }

        std::vector<rerun::Position3D> positions;
        positions.reserve(point_count);
        sensor_msgs::PointCloud2ConstIterator<float> iter_x(*msg, "x"), iter_y(*msg, "y"), iter_z(*msg, "z");

        while (iter_x != iter_x.end())
        {
            // Organized point clouds mark missing measurements with NaN, so we skip points that are not finite.
            if (std::isfinite(*iter_x) && std::isfinite(*iter_y) && std::isfinite(*iter_z))
            {
                positions.push_back({*iter_x, *iter_y, *iter_z});
            }
            ++iter_x, ++iter_y, ++iter_z;
        }

        set_time(msg->header.stamp.sec, msg->header.stamp.nanosec);
        log(
            "",
            rerun::CoordinateFrame(msg->header.frame_id),
            rerun::Points3D(std::move(positions)));
    }
}

#include <pluginlib/class_list_macros.hpp>

PLUGINLIB_EXPORT_CLASS(sfg_rerun_bridge_core_plugins::PointCloudVisualizer, sfg_rerun_bridge_core::VisualizerPluginBase)
