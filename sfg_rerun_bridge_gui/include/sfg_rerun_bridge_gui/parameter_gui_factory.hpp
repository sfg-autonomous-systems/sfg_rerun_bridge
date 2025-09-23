#pragma once

#include <pluginlib/class_loader.hpp>
#include <rclcpp/rclcpp.hpp>
#include <regex>

#include "sfg_rerun_bridge_gui/gui_element.hpp"
#include "sfg_rerun_bridge_gui/parameter_gui_base.hpp"

namespace sfg_rerun_bridge_gui
{
    class ParameterGuiFactory
    {
    public:
        static std::unique_ptr<GuiElement> create(
            rclcpp::Node *node,
            rclcpp::ParameterEventHandler *parameter_event_handler,
            const rclcpp::Parameter &parameter,
            const std::string &display_name);

    private:
        static const std::unordered_map<rclcpp::ParameterType, std::string> s_default_plugins;
        static const std::regex s_plugin_name_regex;
        static const std::regex s_plugin_flags_regex;
        static std::unique_ptr<pluginlib::ClassLoader<ParameterGuiBase>> s_plugin_loader;
        static std::mutex s_mutex;
    };
}