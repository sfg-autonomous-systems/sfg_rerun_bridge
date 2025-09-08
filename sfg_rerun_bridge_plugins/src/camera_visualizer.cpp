#include "sfg_rerun_bridge_plugins/camera_visualizer.hpp"

namespace sfg_rerun_bridge_plugins
{
    void CameraVisualizer::callback(const sensor_msgs::msg::CameraInfo::ConstSharedPtr &camera_info_msg, const sensor_msgs::msg::Image::ConstSharedPtr &image_msg)
    {
        (void)camera_info_msg;
        (void)image_msg;

        // ToDo: Implement this.
    }

    void CameraVisualizer::clear(bool recursive)
    {
        (void)recursive;

        // ToDo: Implement this.
    }
}

#include <pluginlib/class_list_macros.hpp>

// PLUGINLIB_EXPORT_CLASS(sfg_rerun_bridge_plugins::CameraVisualizer, sfg_rerun_bridge_core::message_visualizers::MessageVisualizer)