#include "sfg_rerun_bridge_core/rerun_visualizer_plugin_base.hpp"

namespace sfg_rerun_bridge_core
{
    template <typename... Args>
    void RerunVisualizerPluginBase::rerun_log(Args &&...args) const
    {
        m_recording_stream->log(std::forward<Args>(args)...);
    }

    template <typename ValueType>
    rclcpp::ParameterValue RerunVisualizerPluginBase::declare_parameter(const std::string &name, const std::string &description, const ValueType &default_value)
    {
        auto parameter_name = get_parameter_name(name);
        auto parameter_default_value = rclcpp::ParameterValue(default_value);
        auto iterator = m_initial_parameters.find(name.substr(1));

        if (iterator != m_initial_parameters.end())
        {
            parameter_default_value = iterator->second;
        }

        m_declared_local_parameters.push_back(name);

        return m_node->declare_parameter(
            parameter_name,
            parameter_default_value,
            rcl_interfaces::msg::ParameterDescriptor()
                .set__dynamic_typing(true)
                .set__description(description));
    }
}