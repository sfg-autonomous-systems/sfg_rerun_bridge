#include "sfg_rerun_bridge_core/visualizer_plugin_parameter.hpp"

#include <regex>

#include "sfg_rerun_bridge_core/constants.hpp"

#define STRINGIFY(x) #x

namespace sfg_rerun_bridge_core
{
    template <typename ParameterType>
    template <typename DefaultValueType>
    void VisualizerPluginParameter<ParameterType>::initialize(
        VisualizerPluginBase &visualizer_plugin_base,
        const std::string &name,
        const DefaultValueType &default_value,
        rcl_interfaces::msg::ParameterDescriptor descriptor)
    {
        if (!visualizer_plugin_base.m_initializing)
        {
            throw std::runtime_error("You cannot initialize a plugin parameter outside the function '" STRINGIFY(VisualizerPluginBase::initialize) "'.");
        }

        if (!std::regex_match(name, std::regex(constants::plugin_parameter_name_regex)))
        {
            throw std::invalid_argument("Parameter name '" + name + "' is invalid. It has to match the regex '" + constants::plugin_parameter_name_regex + "'.");
        }

        auto parameter = visualizer_plugin_base.declare_parameter(
            name,
            default_value,
            descriptor,
            [this](const rclcpp::Parameter &parameter)
            {
                std::lock_guard lock(m_visualizer_plugin_base->m_mutex);
                m_value = parameter.template get_value<DefaultValueType>();
            });

        std::lock_guard lock(m_visualizer_plugin_base->m_mutex);
        m_name = parameter.get_name();
        m_value = parameter.template get_value<DefaultValueType>();
        m_visualizer_plugin_base = &visualizer_plugin_base;
    }

    template <typename ParameterType>
    ParameterType VisualizerPluginParameter<ParameterType>::get() const
    {
        if (!m_visualizer_plugin_base)
        {
            throw std::runtime_error("You cannot get the value of an uninitialized plugin parameter.");
        }

        std::lock_guard lock(m_visualizer_plugin_base->m_mutex);
        return m_value;
    }

    template <typename ParameterType>
    template <typename ValueType>
    void VisualizerPluginParameter<ParameterType>::set(ValueType &&value)
    {
        if (!m_visualizer_plugin_base)
        {
            throw std::runtime_error("You cannot set the value of an uninitialized plugin parameter.");
        }

        std::lock_guard lock(m_visualizer_plugin_base->m_mutex);
        m_value = std::forward<ValueType>(value);

        // This will actually cause the parameter callback to be called, which will update m_value again.
        // We could omit the assigment above, but then m_value wouldn't immediately reflect the new value.
        m_visualizer_plugin_base->m_node->set_parameter(rclcpp::Parameter(m_name, std::forward<ValueType>(value)));
    }
}

#undef STRINGIFY