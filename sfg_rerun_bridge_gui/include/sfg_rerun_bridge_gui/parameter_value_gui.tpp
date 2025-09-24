#include "sfg_rerun_bridge_gui/parameter_value_gui.hpp"

#include <imgui.h>

namespace sfg_rerun_bridge_gui
{
    template <typename ValueType>
    ParameterValueGui<ValueType>::ParameterValueGui()
        : ParameterValueGuiBase() {}

    template <typename ValueType>
    ParameterValueGui<ValueType>::~ParameterValueGui()
    {
        if (m_parameter_event_handler && m_parameter_callback_handle)
        {
            m_parameter_event_handler->remove_parameter_callback(m_parameter_callback_handle);
        }
    }

    template <typename ValueType>
    void ParameterValueGui<ValueType>::initialize_internal(
        rclcpp::Node *node,
        rclcpp::ParameterEventHandler *parameter_event_handler,
        const rclcpp::Parameter &parameter,
        const rcl_interfaces::msg::ParameterDescriptor &descriptor,
        ParameterValueGuiFlags flags)
    {
        m_node = node;
        m_parameter_event_handler = parameter_event_handler;
        m_parameter = parameter;
        m_flags = flags;

        m_parameter_callback_handle = m_parameter_event_handler->add_parameter_callback(
            parameter.get_name(),
            std::bind(&ParameterValueGui::parameter_changed_callback, this, std::placeholders::_1));

        try
        {
            parameter_changed_callback(parameter);
        }
        catch (const std::exception &exception)
        {
            RCLCPP_WARN(m_node->get_logger(), "Parameter '%s' not declared.", parameter.get_name().c_str());
        }

        initialize(descriptor, flags);
    }

    template <typename ValueType>
    void ParameterValueGui<ValueType>::initialize(const rcl_interfaces::msg::ParameterDescriptor &, ParameterValueGuiFlags)
    {
    }

    template <typename ValueType>
    void ParameterValueGui<ValueType>::render_internal()
    {
        using namespace magic_enum::bitwise_operators;

        if ((m_flags & ParameterValueGuiFlags::ReadOnly) != ParameterValueGuiFlags::None)
        {
            ImGui::BeginDisabled();
        }

        {
            std::lock_guard lock(m_mutex);

            try
            {
                if (render_value())
                {
                    m_node->set_parameter(rclcpp::Parameter(m_parameter.get_name(), m_display_value));
                }
            }
            catch (const std::exception &exception)
            {
                RCLCPP_ERROR_THROTTLE(
                    m_node->get_logger(),
                    *m_node->get_clock(),
                    1000,
                    "Exception during parameter GUI rendering for parameter '%s': %s",
                    m_parameter.get_name().c_str(), exception.what());
            }
        }

        if ((m_flags & ParameterValueGuiFlags::ReadOnly) != ParameterValueGuiFlags::None)
        {
            ImGui::EndDisabled();
        }
    }

    template <typename ValueType>
    void ParameterValueGui<ValueType>::parameter_changed_callback(const rclcpp::Parameter &parameter)
    {
        constexpr auto parameter_mismatch_error = "Parameter type mismatch";
        m_parameter = parameter;

        try
        {
            std::lock_guard lock(m_mutex);
            m_display_value = m_parameter.get_value<ValueType>();
        }
        catch (const std::exception &exception)
        {
            RCLCPP_ERROR(m_node->get_logger(), "%s: %s", parameter_mismatch_error, exception.what());
        }
    }
}