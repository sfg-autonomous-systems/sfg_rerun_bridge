#pragma once

#include <sensor_msgs/msg/camera_info.hpp>
#include <sensor_msgs/msg/image.hpp>

#include "sfg_rerun_bridge_core/message_visualizer_plugin.hpp"

namespace sfg_rerun_bridge_core_plugins
{
    class CameraVisualizer final : public sfg_rerun_bridge_core::MessageVisualizerPlugin<CameraVisualizer, sensor_msgs::msg::CameraInfo, sensor_msgs::msg::Image>
    {
    public:
        using sfg_rerun_bridge_core::MessageVisualizerPlugin<CameraVisualizer, sensor_msgs::msg::CameraInfo, sensor_msgs::msg::Image>::MessageVisualizerPlugin;

        void callback(const sensor_msgs::msg::CameraInfo::ConstSharedPtr &camera_info_msg, const sensor_msgs::msg::Image::ConstSharedPtr &image_msg) override;
        void clear(bool recursive) override;

        static inline const std::array<std::string, 2> s_topic_parameter_names = {"camera_info", "image"};
    };
}