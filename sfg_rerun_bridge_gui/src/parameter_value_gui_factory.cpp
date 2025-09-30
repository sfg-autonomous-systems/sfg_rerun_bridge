#include "sfg_rerun_bridge_gui/parameter_value_gui_factory.hpp"

#include <regex>

#include "sfg_utils/ros_utils.hpp"

#define STRINGIFY(x) #x

namespace sfg_rerun_bridge_gui
{
    const std::unordered_map<rclcpp::ParameterType, std::string> ParameterValueGuiFactory::s_default_plugins = {
        {rclcpp::ParameterType::PARAMETER_BOOL, "sfg_rerun_bridge_gui_plugins::BoolParameterValueGui"},
        {rclcpp::ParameterType::PARAMETER_DOUBLE, "sfg_rerun_bridge_gui_plugins::DoubleParameterValueGui"},
        {rclcpp::ParameterType::PARAMETER_INTEGER, "sfg_rerun_bridge_gui_plugins::IntParameterValueGui"},
        {rclcpp::ParameterType::PARAMETER_STRING, "sfg_rerun_bridge_gui_plugins::StringParameterValueGui"},
    };
    std::unique_ptr<pluginlib::ClassLoader<ParameterValueGuiBase>> ParameterValueGuiFactory::s_plugin_loader = nullptr;
    std::mutex ParameterValueGuiFactory::s_mutex;

    std::unique_ptr<sfg_imgui_vendor::GuiElement> ParameterValueGuiFactory::create(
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
        auto additional_constraints = sfg_utils::ros_utils::parse_parameters(parameter_descriptor.additional_constraints);

        constexpr auto min_key = "min", max_key = "max", step_key = "step";

        if (parameter_descriptor.floating_point_range.size() > 0)
        {
            additional_constraints[min_key] = rclcpp::ParameterValue(parameter_descriptor.floating_point_range[0].from_value);
            additional_constraints[max_key] = rclcpp::ParameterValue(parameter_descriptor.floating_point_range[0].to_value);
            additional_constraints[step_key] = rclcpp::ParameterValue(parameter_descriptor.floating_point_range[0].step);
        }
        else if (parameter_descriptor.integer_range.size() > 0)
        {
            additional_constraints[min_key] = rclcpp::ParameterValue(static_cast<std::int64_t>(parameter_descriptor.integer_range[0].from_value));
            additional_constraints[max_key] = rclcpp::ParameterValue(static_cast<std::int64_t>(parameter_descriptor.integer_range[0].to_value));
            additional_constraints[step_key] = rclcpp::ParameterValue(static_cast<std::int64_t>(parameter_descriptor.integer_range[0].step));
        }

        // First check if a specific plugin was requested.
        auto plugin_name_iterator = additional_constraints.find("plugin_name");

        if (plugin_name_iterator != additional_constraints.end())
        {
            plugin_name = plugin_name_iterator->second.get<std::string>();
        }
        // If not, fall back to the default plugin for the parameter type.
        else
        {
            auto default_plugin_iterator = s_default_plugins.find(parameter.get_type());

            if (default_plugin_iterator != s_default_plugins.end())
            {
                plugin_name = default_plugin_iterator->second;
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
        auto plugin_flags_iterator = additional_constraints.find("plugin_flags");

        if (plugin_flags_iterator != additional_constraints.end())
        {
            flags = magic_enum::enum_cast<ParameterValueGuiFlags>(plugin_flags_iterator->second.get<std::string>()).value_or(ParameterValueGuiFlags::None);
        }

        instance->initialize_internal(node, parameter_event_handler, parameter, additional_constraints, flags);
        return std::unique_ptr<sfg_imgui_vendor::GuiElement>(dynamic_cast<sfg_imgui_vendor::GuiElement *>(instance.release()));
    }
}

#undef STRINGIFY