#pragma once

#include <sensor_msgs/msg/point_cloud2.hpp>

#include "sfg_rerun_bridge_core/message_visualizer_plugin.hpp"

namespace sfg_rerun_bridge_core_plugins
{
    class PointCloud2Visualizer final : public sfg_rerun_bridge_core::MessageVisualizerPlugin<PointCloud2Visualizer, sensor_msgs::msg::PointCloud2>
    {
    public:
        static inline const std::array<TopicInfo, 1> s_topic_infos = {
            {{"point_cloud", rclcpp::ReliabilityPolicy::BestEffort}}};

        void callback(const sensor_msgs::msg::PointCloud2::ConstSharedPtr &msg);
        void clear() override;
    };
}