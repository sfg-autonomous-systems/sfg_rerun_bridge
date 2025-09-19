#include "sfg_rerun_bridge/gui_elements/ros_parameters/parameter.hpp"

#include <imgui.h>

namespace sfg_rerun_bridge::gui_elements::ros_parameters
{
    template <typename ValueType>
    Parameter<ValueType>::Parameter(
        rclcpp::Node *node,
        rclcpp::ParameterEventHandler *parameter_event_handler,
        const rclcpp::Parameter &parameter,
        const std::string &display_name,
        ParameterFlags flags)
        : GuiElement(),
          m_node(node),
          m_parameter(parameter),
          m_display_value(),
          m_parameter_event_handler(parameter_event_handler),
          m_display_name(display_name),
          m_flags(flags)
    {
        m_parameter_callback_handle = m_parameter_event_handler->add_parameter_callback(
            parameter.get_name(),
            std::bind(&Parameter::parameter_changed_callback, this, std::placeholders::_1));

        try
        {
            parameter_changed_callback(parameter);
        }
        catch (const std::exception &exception)
        {
            RCLCPP_WARN(m_node->get_logger(), "Parameter '%s' not declared.", parameter.get_name().c_str());
        }
    }

    template <typename ValueType>
    Parameter<ValueType>::~Parameter()
    {
        if (m_parameter_event_handler && m_parameter_callback_handle)
        {
            m_parameter_event_handler->remove_parameter_callback(m_parameter_callback_handle);
        }
    }

    template <typename ValueType>
    void Parameter<ValueType>::render_internal()
    {
        ImGui::Text("%s", m_display_name.c_str());
        ImGui::SameLine();

        using namespace magic_enum::bitwise_operators;

        if ((m_flags & ParameterFlags::ReadOnly) != ParameterFlags::None)
        {
            ImGui::BeginDisabled();
        }

        if (render_value())
        {
            m_node->set_parameter(rclcpp::Parameter(m_parameter.get_name(), m_display_value));
        }

        if ((m_flags & ParameterFlags::ReadOnly) != ParameterFlags::None)
        {
            ImGui::EndDisabled();
        }
    }

    template <typename ValueType>
    void Parameter<ValueType>::parameter_changed_callback(const rclcpp::Parameter &parameter)
    {
        constexpr auto parameter_mismatch_error = "Parameter type mismatch";
        m_parameter = parameter;

        try
        {
            m_display_value = m_parameter.get_value<ValueType>();
        }
        catch (const std::exception &exception)
        {
            RCLCPP_ERROR(m_node->get_logger(), "%s: %s", parameter_mismatch_error, exception.what());
        }
    }
}