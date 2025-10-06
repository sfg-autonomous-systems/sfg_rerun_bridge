#pragma once

#include <sensor_msgs/msg/camera_info.hpp>
#include <sensor_msgs/msg/image.hpp>

#include "sfg_rerun_bridge_core/message_visualizer_plugin.hpp"
#include "sfg_rerun_bridge_core/visualizer_plugin_parameter.hpp"

namespace sfg_rerun_bridge_core_plugins
{
    class CameraVisualizer final : public sfg_rerun_bridge_core::MessageVisualizerPlugin<CameraVisualizer, sensor_msgs::msg::CameraInfo, sensor_msgs::msg::Image>
    {
    public:
        static inline const std::array<TopicInfo, 2> s_topic_infos = {
            {{"camera_info", rclcpp::ReliabilityPolicy::BestEffort},
             {"image", rclcpp::ReliabilityPolicy::BestEffort}}};

        void callback(const sensor_msgs::msg::CameraInfo::ConstSharedPtr &camera_info_msg, const sensor_msgs::msg::Image::ConstSharedPtr &image_msg);
        void clear() override;
    };
}