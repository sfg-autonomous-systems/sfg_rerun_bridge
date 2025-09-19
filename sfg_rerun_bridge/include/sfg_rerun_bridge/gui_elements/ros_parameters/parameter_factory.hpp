#pragma once

#include <rclcpp/rclcpp.hpp>
#include <regex>

#include "sfg_rerun_bridge/gui_elements/gui_element.hpp"

namespace sfg_rerun_bridge::gui_elements::ros_parameters
{
    class ParameterFactory
    {
    public:
        static std::unique_ptr<GuiElement> create(
            rclcpp::Node *node,
            rclcpp::ParameterEventHandler *parameter_event_handler,
            const rclcpp::Parameter &parameter,
            const std::string &display_name);
    };
}