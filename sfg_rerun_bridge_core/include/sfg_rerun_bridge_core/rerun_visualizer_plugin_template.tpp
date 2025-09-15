#include "sfg_rerun_bridge_core/rerun_visualizer_plugin_template.hpp"

#include "sfg_rerun_bridge_core/rerun_bridge_core_constants.hpp"

#define STRINGIFY(x) #x

namespace sfg_rerun_bridge_core
{
    template <typename Derived>
    void RerunVisualizerPluginTemplate<Derived>::declare_plugin_parameters() {}

    template <typename Derived>
    template <typename ValueType, typename MemberType>
    auto RerunVisualizerPluginTemplate<Derived>::declare_plugin_parameter(const std::string &name, const std::string &description, const ValueType &default_value, MemberType Derived::*member)
    {
        if (
            name.empty() ||
            name[0] == '.' ||
            name[0] == '_' ||
            std::isdigit(name[0]) ||
            name.find_first_not_of("abcdefghijklmnopqrstuvwxyz0123456789_.") != std::string::npos)
        {
            throw std::invalid_argument("Parameter name '" + name + "' is invalid. It should only contain lowercase alphanumeric characters, underscores, and dots, not start with a digit, underscore, or dot, and not be empty.");
        }

        const auto parameter_name = plugin_parameters_sub_namespace + ("." + name);

        m_plugin_parameter_updaters[get_parameter_name(parameter_name)] = [&](const rclcpp::Parameter &parameter)
        {
            static_cast<Derived *>(this)->*member = parameter.get_value<ValueType>();
        };

        rclcpp::ParameterValue default_parameter_value = rclcpp::ParameterValue(default_value);
        auto iterator = m_initial_parameters.find(std::string(plugin_parameters_sub_namespace).substr(1) + "." + name);

        if (iterator != m_initial_parameters.end())
        {
            default_parameter_value = iterator->second;
        }

        return declare_parameter(parameter_name, description, default_parameter_value);
    }

    template <typename Derived>
    void RerunVisualizerPluginTemplate<Derived>::cleanup()
    {
        m_plugin_parameter_updaters.clear();
        RerunVisualizerPluginBase::cleanup();
    }

    template <typename Derived>
    void RerunVisualizerPluginTemplate<Derived>::declare_parameters()
    {
        RerunVisualizerPluginBase::declare_parameters();
        declare_plugin_parameters();
    }

    template <typename Derived>
    void RerunVisualizerPluginTemplate<Derived>::parameter_changed_callback(const rclcpp::Parameter &parameter)
    {
        RerunVisualizerPluginBase::parameter_changed_callback(parameter);

        auto iterator = m_plugin_parameter_updaters.find(parameter.get_name());

        if (iterator != m_plugin_parameter_updaters.end())
        {
            iterator->second(parameter);
        }
    }
}

#undef STRINGIFY