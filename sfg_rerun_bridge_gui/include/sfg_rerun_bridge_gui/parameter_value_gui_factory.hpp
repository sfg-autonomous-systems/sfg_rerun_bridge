#pragma once

#include <pluginlib/class_loader.hpp>
#include <rclcpp/rclcpp.hpp>

#include "sfg_rerun_bridge_gui/parameter_value_gui_base.hpp"

namespace sfg_rerun_bridge_gui
{
    class ParameterValueGuiFactory
    {
    public:
        ParameterValueGuiFactory();

        pluginlib::UniquePtr<ParameterValueGuiBase> create(
            rclcpp::Node *node,
            rclcpp::ParameterEventHandler *parameter_event_handler,
            const rclcpp::Parameter &parameter);

    private:
        static const std::unordered_map<rclcpp::ParameterType, std::string> s_default_plugins;

        std::shared_ptr<pluginlib::ClassLoader<ParameterValueGuiBase>> m_plugin_loader;
    };
}
