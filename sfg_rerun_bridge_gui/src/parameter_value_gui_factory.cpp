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
        auto additional_constraints = parse_additional_constraints(parameter_descriptor.additional_constraints);

        // First check if a specific plugin was requested.
        auto plugin_name_iterator = additional_constraints.find("plugin_name");

        if (plugin_name_iterator != additional_constraints.end())
        {
            plugin_name = plugin_name_iterator->second;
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
            flags = magic_enum::enum_cast<ParameterValueGuiFlags>(plugin_flags_iterator->second).value_or(ParameterValueGuiFlags::None);
        }

        instance->initialize_internal(node, parameter_event_handler, parameter, additional_constraints, flags);
        return std::unique_ptr<sfg_imgui_vendor::GuiElement>(dynamic_cast<sfg_imgui_vendor::GuiElement *>(instance.release()));
    }

    std::unordered_map<std::string, std::string> ParameterValueGuiFactory::parse_additional_constraints(const std::string &additional_constraints)
    {
        // Regex featuring 4 capture groups:
        // 4. Quoted value ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━┓
        // 3. Unquoted value ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━┓           ┃
        // 2. Unquoted key ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━┓              ┃           ┃
        // 1. Quoted key ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━┓           ┃              ┃           ┃
        //                                                ┃           ┃              ┃           ┃
        //                                          ┏━━━━━┻━━━━━━┓ ┏━━┻━━┓      ┏━━━━┻━━━━━┓ ┏━━━┻━━━┓
        static const std::regex key_value_regex("(?:\"([^\":=]+)\"|([^ ]+)):=(?:\"([^\"]+)\"|([^\" ]+))");

        std::unordered_map<std::string, std::string> result;
        std::sregex_iterator begin(additional_constraints.begin(), additional_constraints.end(), key_value_regex);
        std::sregex_iterator end;

        for (auto iterator = begin; iterator != end; ++iterator)
        {
            if (iterator->size() != 5) // The full match + 4 capture groups
            {
                continue;
            }

            // The key is either in group 1 (quoted) or group 2 (unquoted).
            std::string key = (*iterator)[1].matched ? (*iterator)[1].str() : (*iterator)[2].str();

            // The value is either in group 3 (quoted) or group 4 (unquoted).
            std::string value = (*iterator)[3].matched ? (*iterator)[3].str() : (*iterator)[4].str();

            result.emplace(key, value);
        }

        return result;
    }
}

#undef STRINGIFY