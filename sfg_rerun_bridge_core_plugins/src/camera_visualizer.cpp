#include "sfg_rerun_bridge_core_plugins/camera_visualizer.hpp"

namespace sfg_rerun_bridge_core_plugins
{

    message_filters::sync_policies::ExactTime<sensor_msgs::msg::CameraInfo, sensor_msgs::msg::Image> CameraVisualizer::create_sync_policy(std::uint32_t queue_size)
    {
        return message_filters::sync_policies::ExactTime<sensor_msgs::msg::CameraInfo, sensor_msgs::msg::Image>(queue_size);
    }

    void CameraVisualizer::callback(const sensor_msgs::msg::CameraInfo::ConstSharedPtr &camera_info_msg, const sensor_msgs::msg::Image::ConstSharedPtr &image_msg)
    {
        (void)camera_info_msg;
        (void)image_msg;

        // ToDo: Implement this.
    }

    void CameraVisualizer::clear()
    {
        // ToDo: Implement this.
    }
}

#include <pluginlib/class_list_macros.hpp>

PLUGINLIB_EXPORT_CLASS(sfg_rerun_bridge_core_plugins::CameraVisualizer, sfg_rerun_bridge_core::VisualizerPluginBase)