#include "sfg_rerun_bridge_gui/parameter_gui.hpp"

#include <imgui.h>

namespace sfg_rerun_bridge_gui
{
    template <typename ValueType>
    ParameterGui<ValueType>::ParameterGui()
        : ParameterGuiBase() {}

    template <typename ValueType>
    ParameterGui<ValueType>::~ParameterGui()
    {
        if (m_parameter_event_handler && m_parameter_callback_handle)
        {
            m_parameter_event_handler->remove_parameter_callback(m_parameter_callback_handle);
        }
    }

    template <typename ValueType>
    void ParameterGui<ValueType>::initialize(
        rclcpp::Node *node,
        rclcpp::ParameterEventHandler *parameter_event_handler,
        const rclcpp::Parameter &parameter,
        const std::string &display_name,
        ParameterGuiFlags flags)
    {
        m_node = node;
        m_parameter_event_handler = parameter_event_handler;
        m_parameter = parameter;
        m_display_name = display_name;
        m_flags = flags;

        m_parameter_callback_handle = m_parameter_event_handler->add_parameter_callback(
            parameter.get_name(),
            std::bind(&ParameterGui::parameter_changed_callback, this, std::placeholders::_1));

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
    void ParameterGui<ValueType>::render_internal()
    {
        ImGui::Text("%s", m_display_name.c_str());
        ImGui::SameLine();

        using namespace magic_enum::bitwise_operators;

        if ((m_flags & ParameterGuiFlags::ReadOnly) != ParameterGuiFlags::None)
        {
            ImGui::BeginDisabled();
        }

        if (render_value())
        {
            m_node->set_parameter(rclcpp::Parameter(m_parameter.get_name(), m_display_value));
        }

        if ((m_flags & ParameterGuiFlags::ReadOnly) != ParameterGuiFlags::None)
        {
            ImGui::EndDisabled();
        }
    }

    template <typename ValueType>
    void ParameterGui<ValueType>::parameter_changed_callback(const rclcpp::Parameter &parameter)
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