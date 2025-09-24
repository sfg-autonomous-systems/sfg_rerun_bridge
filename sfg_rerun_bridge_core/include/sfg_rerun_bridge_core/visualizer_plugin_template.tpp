#include "sfg_rerun_bridge_core/visualizer_plugin_template.hpp"

#include <regex>

#include "sfg_rerun_bridge_core/constants.hpp"
#include "sfg_utils/cpp_utils.hpp"

#define STRINGIFY(x) #x

namespace sfg_rerun_bridge_core
{
    template <typename Derived>
    void VisualizerPluginTemplate<Derived>::declare_plugin_parameters() {}

    template <typename Derived>
    template <typename ValueType, typename MemberType>
    auto VisualizerPluginTemplate<Derived>::declare_plugin_parameter(MemberType Derived::*member, const std::string &name, const ValueType &default_value, rcl_interfaces::msg::ParameterDescriptor descriptor)
    {
        if (!m_declaring_plugin_parameters)
        {
            throw std::runtime_error("You cannot declare plugin parameters outside the " STRINGIFY(declare_plugin_parameters()) " function.");
        }

        if (!std::regex_match(name, std::regex(constants::plugin_parameter_name_regex)))
        {
            throw std::invalid_argument("Parameter name '" + name + "' is invalid. It has to match the regex '" + constants::plugin_parameter_name_regex + "'.");
        }

        const auto parameter_name = constants::plugin_parameters_sub_namespace + ("." + name);

        m_plugin_parameter_updaters[get_parameter_name(parameter_name)] = [&](const rclcpp::Parameter &parameter)
        {
            static_cast<Derived *>(this)->*member = parameter.get_value<ValueType>();
        };

        rclcpp::ParameterValue default_parameter_value = rclcpp::ParameterValue(default_value);
        auto iterator = m_initial_parameters.find(std::string(constants::plugin_parameters_sub_namespace).substr(1) + "." + name);

        if (iterator != m_initial_parameters.end())
        {
            default_parameter_value = iterator->second;
        }

        return declare_parameter(parameter_name, default_parameter_value, descriptor);
    }

    template <typename Derived>
    VisualizerPluginTemplate<Derived>::DeclaringParametersGuard::DeclaringParametersGuard(bool &flag)
        : m_flag(flag)
    {
        m_flag = true;
    }

    template <typename Derived>
    VisualizerPluginTemplate<Derived>::DeclaringParametersGuard::~DeclaringParametersGuard()
    {
        m_flag = false;
    }

    template <typename Derived>
    void VisualizerPluginTemplate<Derived>::cleanup()
    {
        m_plugin_parameter_updaters.clear();
        VisualizerPluginBase::cleanup();
    }

    template <typename Derived>
    void VisualizerPluginTemplate<Derived>::declare_parameters()
    {
        VisualizerPluginBase::declare_parameters();

        try
        {
            auto guard = DeclaringParametersGuard(m_declaring_plugin_parameters);
            declare_plugin_parameters();
        }
        catch (const std::exception &exception)
        {
            RCLCPP_ERROR(
                m_node->get_logger(),
                "Visualizer '%s' of type '%s' threw an exception while declaring plugin parameters: %s",
                get_identifier().c_str(),
                m_plugin_name.c_str(),
                exception.what());
        }
    }

    template <typename Derived>
    void VisualizerPluginTemplate<Derived>::parameter_changed_callback(const rclcpp::Parameter &parameter)
    {
        VisualizerPluginBase::parameter_changed_callback(parameter);

        auto iterator = m_plugin_parameter_updaters.find(parameter.get_name());

        if (iterator != m_plugin_parameter_updaters.end())
        {
            iterator->second(parameter);
        }
    }
}

#undef STRINGIFY