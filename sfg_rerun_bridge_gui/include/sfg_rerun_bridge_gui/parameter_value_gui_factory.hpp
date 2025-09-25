#pragma once

#include <pluginlib/class_loader.hpp>
#include <rclcpp/rclcpp.hpp>

#include "sfg_rerun_bridge_gui/gui_element.hpp"
#include "sfg_rerun_bridge_gui/parameter_value_gui_base.hpp"

namespace sfg_rerun_bridge_gui
{
    class ParameterValueGuiFactory
    {
    public:
        static std::unique_ptr<GuiElement> create(
            rclcpp::Node *node,
            rclcpp::ParameterEventHandler *parameter_event_handler,
            const rclcpp::Parameter &parameter);

    private:
        static std::unordered_map<std::string, std::string> parse_additional_constraints(const std::string &additional_constraints);

        static const std::unordered_map<rclcpp::ParameterType, std::string> s_default_plugins;
        static std::unique_ptr<pluginlib::ClassLoader<ParameterValueGuiBase>> s_plugin_loader;
        static std::mutex s_mutex;
    };
}