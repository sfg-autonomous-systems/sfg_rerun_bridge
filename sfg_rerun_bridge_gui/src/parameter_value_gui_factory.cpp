#include "sfg_rerun_bridge_gui/parameter_value_gui_factory.hpp"

#include <regex>

#define STRINGIFY(x) #x

namespace sfg_rerun_bridge_gui
{
    const std::unordered_map<rclcpp::ParameterType, std::string> ParameterValueGuiFactory::s_default_plugins = {
        {rclcpp::ParameterType::PARAMETER_BOOL, "sfg_rerun_bridge_gui_plugins::BoolParameterValueGui"},
        {rclcpp::ParameterType::PARAMETER_DOUBLE, "sfg_rerun_bridge_gui_plugins::DoubleParameterValueGui"},
        {rclcpp::ParameterType::PARAMETER_INTEGER, "sfg_rerun_bridge_gui_plugins::IntParameterValueGui"},
        {rclcpp::ParameterType::PARAMETER_STRING, "sfg_rerun_bridge_gui_plugins::StringParameterValueGui"},
    };
    const std::regex ParameterValueGuiFactory::s_plugin_name_regex("plugin_name:=([^ ]+)");
    const std::regex ParameterValueGuiFactory::s_plugin_flags_regex("plugin_flags:=([^ ]+)");
    std::unique_ptr<pluginlib::ClassLoader<ParameterValueGuiBase>> ParameterValueGuiFactory::s_plugin_loader = nullptr;
    std::mutex ParameterValueGuiFactory::s_mutex;

    std::unique_ptr<GuiElement> ParameterValueGuiFactory::create(
        rclcpp::Node *node,
        rclcpp::ParameterEventHandler *parameter_event_handler,
        const rclcpp::Parameter &parameter)
    {
        if (!s_plugin_loader)
        {
            std::lock_guard lock(s_mutex);
            s_plugin_loader = std::make_unique<pluginlib::ClassLoader<ParameterValueGuiBase>>(
                STRINGIFY(sfg_rerun_bridge_gui),
                STRINGIFY(sfg_rerun_bridge_gui::ParameterValueGuiBase));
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
        // we fall back to the unsupported parameter value GUI.
        pluginlib::UniquePtr<ParameterValueGuiBase> instance;

        try
        {
            std::lock_guard lock(s_mutex);
            instance = s_plugin_loader->createUniqueInstance(plugin_name);
        }
        catch (const pluginlib::PluginlibException &exception)
        {
            std::lock_guard lock(s_mutex);
            instance = s_plugin_loader->createUniqueInstance("sfg_rerun_bridge_gui_plugins::UnsupportedParameterValueGui");
        }

        // Extract any flags that were specified in the parameter description.
        ParameterValueGuiFlags flags = ParameterValueGuiFlags::None;

        if (std::regex_search(parameter_descriptor.additional_constraints, match, s_plugin_flags_regex) && match.size() == 2)
        {
            flags = magic_enum::enum_cast<ParameterValueGuiFlags>(match[1].str()).value_or(ParameterValueGuiFlags::None);
        }

        instance->initialize_internal(node, parameter_event_handler, parameter, parameter_descriptor, flags);
        return std::unique_ptr<GuiElement>(dynamic_cast<GuiElement *>(instance.release()));
    }
}

#undef STRINGIFY