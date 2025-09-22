#pragma once

#include <rclcpp/rclcpp.hpp>
#include <regex>

#include "sfg_rerun_bridge_gui/gui_element.hpp"

namespace sfg_rerun_bridge_gui::ros_parameters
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