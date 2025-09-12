#pragma once

#include <rclcpp/rclcpp.hpp>

namespace sfg_rerun_bridge
{
    class RerunBridgeGui : public rclcpp::Node
    {
    public:
        RerunBridgeGui(const rclcpp::NodeOptions &options);
    };
}