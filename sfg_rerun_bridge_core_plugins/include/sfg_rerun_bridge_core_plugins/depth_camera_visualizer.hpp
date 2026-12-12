#pragma once

#include <message_filters/sync_policies/exact_time.hpp>
#include <sensor_msgs/msg/camera_info.hpp>
#include <sensor_msgs/msg/image.hpp>

#include "sfg_rerun_bridge_core/message_visualizer_plugin.hpp"
#include "sfg_rerun_bridge_core/visualizer_plugin_parameter.hpp"

namespace sfg_rerun_bridge_core_plugins
{
    class DepthCameraVisualizer final : public sfg_rerun_bridge_core::MessageVisualizerPlugin<DepthCameraVisualizer, sensor_msgs::msg::CameraInfo, sensor_msgs::msg::Image>
    {
    public:
        static inline const std::array<TopicInfo, 2> s_topic_infos = {
            {{"camera_info", "", rclcpp::ReliabilityPolicy::BestEffort},
             {"depth_image", "", rclcpp::ReliabilityPolicy::BestEffort, rclcpp::DurabilityPolicy::Volatile, rclcpp::HistoryPolicy::KeepLast, 1}}};

        static message_filters::sync_policies::ExactTime<sensor_msgs::msg::CameraInfo, sensor_msgs::msg::Image> create_sync_policy(std::uint32_t queue_size);

        void initialize() override;
        void callback(const sensor_msgs::msg::CameraInfo::ConstSharedPtr &camera_info_msg, const sensor_msgs::msg::Image::ConstSharedPtr &image_msg);

    private:
        // ROS parameters
        sfg_rerun_bridge_core::VisualizerPluginParameter<double> m_depth_scale;
        sfg_rerun_bridge_core::VisualizerPluginParameter<double> m_image_plane_distance;
    };
}
