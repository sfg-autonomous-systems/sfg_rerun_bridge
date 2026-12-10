#include "sfg_rerun_bridge_core/visualizer_plugin_base.hpp"

#include <utility>

#include "sfg_rerun_bridge_core/parameter_utils.hpp"

namespace sfg_rerun_bridge_core
{
    template <typename... Args>
    void VisualizerPluginBase::log(const std::string &relative_entity_path, Args &&...args)
    {
        auto absolute_entity_path = get_absolute_entity_path(relative_entity_path);
        {
            std::lock_guard lock(m_mutex);
            m_logged_entity_paths.insert(absolute_entity_path);
        }
        m_context.m_recording_stream->log(absolute_entity_path, std::forward<Args>(args)...);
    }

    template <typename... Args>
    void VisualizerPluginBase::log_static(const std::string &relative_entity_path, Args &&...args)
    {
        // Static data is not tracked in 'm_logged_entity_paths' because static cannot be cleared reliably.
        auto absolute_entity_path = get_absolute_entity_path(relative_entity_path);
        m_context.m_recording_stream->log_static(absolute_entity_path, std::forward<Args>(args)...);
    }

    template <typename... Args, typename FunctionType>
    auto VisualizerPluginBase::make_guarded_callback(FunctionType &&function) const
    {
        return [guard = m_callback_guard, function = std::forward<FunctionType>(function)](Args... args)
        {
            std::lock_guard lock(guard->m_mutex);

            if (guard->m_destroyed)
            {
                return;
            }
            function(std::forward<Args>(args)...);
        };
    }

    template <typename DefaultValueType>
    rclcpp::Parameter VisualizerPluginBase::declare_parameter(
        const std::string &name,
        const DefaultValueType &default_value,
        rcl_interfaces::msg::ParameterDescriptor descriptor,
        std::function<void(const rclcpp::Parameter &)> value_changed_callback)
    {
        auto parameter_name = get_visualizer_parameter_name(m_identifier, name);
        auto parameter_default_value = rclcpp::ParameterValue(default_value);
        auto iterator = m_initial_parameters.find(name.substr(1));

        if (iterator != m_initial_parameters.end())
        {
            parameter_default_value = iterator->second;
        }

        // We declare the parameter via the ROS API first before updating our
        // internal bookkeeping because the ROS API might throw.
        auto parameter = rclcpp::Parameter(
            parameter_name,
            m_context.m_node->declare_parameter(
                parameter_name,
                parameter_default_value,
                descriptor.set__dynamic_typing(true)));
        {
            std::lock_guard lock(m_mutex);
            m_declared_parameters.try_emplace(parameter_name, value_changed_callback);
        }
        return parameter;
    }
}
