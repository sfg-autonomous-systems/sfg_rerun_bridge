#pragma once

#include <sensor_msgs/msg/point_cloud2.hpp>

#include "sfg_rerun_bridge_core/message_visualizer_plugin.hpp"

namespace sfg_rerun_bridge_plugins
{
    class PointCloud2Visualizer : public sfg_rerun_bridge_core::MessageVisualizerPlugin<PointCloud2Visualizer, sensor_msgs::msg::PointCloud2>
    {
    public:
        using sfg_rerun_bridge_core::MessageVisualizerPlugin<PointCloud2Visualizer, sensor_msgs::msg::PointCloud2>::MessageVisualizerPlugin;

        static inline const std::array<std::string, 1> s_topic_parameter_names = {"point_cloud"};

    private:
        void callback(const sensor_msgs::msg::PointCloud2::ConstSharedPtr &msg) override;
        void clear(bool recursive) override;
    };
}