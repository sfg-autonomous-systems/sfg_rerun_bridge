#pragma once

#include <rclcpp/rclcpp.hpp>

#include "sfg_rerun_bridge_gui/gui_element.hpp"
#include "sfg_rerun_bridge_gui/parameter_value_gui_flags.hpp"

namespace sfg_rerun_bridge_gui
{
    class ParameterValueGuiBase : public GuiElement
    {
    public:
        virtual void initialize(
            rclcpp::Node *node,
            rclcpp::ParameterEventHandler *parameter_event_handler,
            const rclcpp::Parameter &parameter,
            ParameterValueGuiFlags flags = ParameterValueGuiFlags::None) = 0;
    };
}