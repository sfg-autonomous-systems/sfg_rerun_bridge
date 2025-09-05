#pragma once

#include <sensor_msgs/msg/point_cloud2.hpp>

#include "sfg_rerun_bridge/message_visualizers/message_visualizer.hpp"

namespace sfg_rerun_bridge::message_visualizers::plugins
{
    class PointCloud2Visualizer : public MessageVisualizer<sensor_msgs::msg::PointCloud2>
    {
    public:
        using MessageVisualizer<sensor_msgs::msg::PointCloud2>::MessageVisualizer;

    private:
        void callback(const sensor_msgs::msg::PointCloud2::ConstSharedPtr &msg) override;
        void clear(bool recursive) override;
    };
}