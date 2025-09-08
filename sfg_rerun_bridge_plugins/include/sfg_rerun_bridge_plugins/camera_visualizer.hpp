#pragma once

#include <sensor_msgs/msg/camera_info.hpp>
#include <sensor_msgs/msg/image.hpp>

#include "sfg_rerun_bridge_core/message_visualizer_plugin.hpp"

namespace sfg_rerun_bridge_plugins
{
    class CameraVisualizer : public sfg_rerun_bridge_core::MessageVisualizerPlugin<CameraVisualizer, sensor_msgs::msg::CameraInfo, sensor_msgs::msg::Image>
    {
    public:
        using sfg_rerun_bridge_core::MessageVisualizerPlugin<CameraVisualizer, sensor_msgs::msg::CameraInfo, sensor_msgs::msg::Image>::MessageVisualizerPlugin;

        static inline const std::array<std::string, 2> s_topic_parameter_names = {"camera_info", "image"};

    private:
        void callback(const sensor_msgs::msg::CameraInfo::ConstSharedPtr &camera_info_msg, const sensor_msgs::msg::Image::ConstSharedPtr &image_msg) override;
        void clear(bool recursive) override;
    };
}