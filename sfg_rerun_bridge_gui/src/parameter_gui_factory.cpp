#include "sfg_rerun_bridge_gui/parameter_gui_factory.hpp"

#include <regex>

#define STRINGIFY(x) #x

namespace sfg_rerun_bridge_gui
{
    const std::unordered_map<rclcpp::ParameterType, std::string> ParameterGuiFactory::s_default_plugins = {
        {rclcpp::ParameterType::PARAMETER_BOOL, "sfg_rerun_bridge_gui_plugins::BoolParameterGui"},
        {rclcpp::ParameterType::PARAMETER_DOUBLE, "sfg_rerun_bridge_gui_plugins::DoubleParameterGui"},
        {rclcpp::ParameterType::PARAMETER_INTEGER, "sfg_rerun_bridge_gui_plugins::IntParameterGui"},
        {rclcpp::ParameterType::PARAMETER_STRING, "sfg_rerun_bridge_gui_plugins::StringParameterGui"},
    };
    const std::regex ParameterGuiFactory::s_plugin_name_regex("plugin_name:=([^ ]+)");
    const std::regex ParameterGuiFactory::s_plugin_flags_regex("plugin_flags:=([^ ]+)");
    std::unique_ptr<pluginlib::ClassLoader<ParameterGuiBase>> ParameterGuiFactory::s_plugin_loader = nullptr;
    std::mutex ParameterGuiFactory::s_mutex;

    std::unique_ptr<GuiElement> ParameterGuiFactory::create(
        rclcpp::Node *node,
        rclcpp::ParameterEventHandler *parameter_event_handler,
        const rclcpp::Parameter &parameter,
        const std::string &display_name)
    {
        if (!s_plugin_loader)
        {
            std::lock_guard lock(s_mutex);
            s_plugin_loader = std::make_unique<pluginlib::ClassLoader<ParameterGuiBase>>(
                STRINGIFY(sfg_rerun_bridge_gui),
                STRINGIFY(sfg_rerun_bridge_gui::ParameterGuiBase));
        }

        std::string plugin_name = "";
        auto parameter_descriptor = node->describe_parameter(parameter.get_name());

        // First check if a specific plugin was requested.
        std::smatch match;

        if (std::regex_search(parameter_descriptor.additional_constraints, match, s_plugin_name_regex) && match.size() == 2)
        {
            plugin_name = match[1];
        }
        // If not, fall back to the default plugin for the parameter type.
        else
        {
            auto iterator = s_default_plugins.find(parameter.get_type());

            if (iterator != s_default_plugins.end())
            {
                plugin_name = iterator->second;
            }
        }

        // At this point the plugin name is either...
        //
        // (1) a specific plugin requested by the user,
        // (2) the default plugin for the parameter type, or
        // (3) still empty if the parameter type is unsupported.
        //
        // In any case, we try to create the plugin instance. If that fails,
        // we fall back to the unsupported parameter GUI.
        pluginlib::UniquePtr<ParameterGuiBase> instance;

        try
        {
            std::lock_guard lock(s_mutex);
            instance = s_plugin_loader->createUniqueInstance(plugin_name);
        }
        catch (const pluginlib::PluginlibException &exception)
        {
            std::lock_guard lock(s_mutex);
            instance = s_plugin_loader->createUniqueInstance("sfg_rerun_bridge_gui_plugins::UnsupportedParameterGui");
        }

        // Extract any flags that were specified in the parameter description.
        ParameterGuiFlags flags = ParameterGuiFlags::None;

        if (std::regex_search(parameter_descriptor.additional_constraints, match, s_plugin_flags_regex) && match.size() == 2)
        {
            flags = magic_enum::enum_cast<ParameterGuiFlags>(match[1].str()).value_or(ParameterGuiFlags::None);
        }

        instance->initialize(node, parameter_event_handler, parameter, display_name, flags);
        return std::unique_ptr<GuiElement>(dynamic_cast<GuiElement *>(instance.release()));
    }
}

#undef STRINGIFY