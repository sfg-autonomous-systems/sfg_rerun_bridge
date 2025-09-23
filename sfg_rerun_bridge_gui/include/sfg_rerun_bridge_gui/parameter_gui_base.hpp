#pragma once

#include <rclcpp/rclcpp.hpp>

#include "sfg_rerun_bridge_gui/gui_element.hpp"
#include "sfg_rerun_bridge_gui/parameter_gui_flags.hpp"

namespace sfg_rerun_bridge_gui
{
    class ParameterGuiBase : public GuiElement
    {
    public:
        virtual void initialize(
            rclcpp::Node *node,
            rclcpp::ParameterEventHandler *parameter_event_handler,
            const rclcpp::Parameter &parameter,
            const std::string &display_name,
            ParameterGuiFlags flags = ParameterGuiFlags::None) = 0;
    };
}