#pragma once

#include <rclcpp/rclcpp.hpp>

#include "sfg_rerun_bridge_gui/gui_element.hpp"
#include "sfg_rerun_bridge_gui/parameter_value_gui_flags.hpp"

namespace sfg_rerun_bridge_gui
{
    class ParameterValueGuiFactory;

    class ParameterValueGuiBase : public GuiElement
    {
        friend class ParameterValueGuiFactory;

    protected:
        virtual void initialize_internal(
            rclcpp::Node *node,
            rclcpp::ParameterEventHandler *parameter_event_handler,
            const rclcpp::Parameter &parameter,
            const std::unordered_map<std::string, std::string> &additional_constraints,
            ParameterValueGuiFlags flags = ParameterValueGuiFlags::None) = 0;
    };
}