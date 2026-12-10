#include "sfg_rerun_bridge_gui/parameter_value_gui.hpp"

#include <imgui/imgui.h>

#include "sfg_imgui_vendor/disabled_guard.hpp"

namespace sfg_rerun_bridge_gui
{
    template <typename ValueType>
    ParameterValueGui<ValueType>::ParameterValueGui() : ParameterValueGuiBase()
    {
    }

    template <typename ValueType>
    ParameterValueGui<ValueType>::~ParameterValueGui()
    {
        if (m_parameter_event_handler && m_parameter_callback_handle)
        {
            m_parameter_event_handler->remove_parameter_callback(m_parameter_callback_handle);
        }
    }

    template <typename ValueType>
    void ParameterValueGui<ValueType>::initialize(const std::unordered_map<std::string, rclcpp::ParameterValue> &additional_constraints)
    {
    }

    template <typename ValueType>
    void ParameterValueGui<ValueType>::initialize_internal(
        rclcpp::Node *node,
        rclcpp::ParameterEventHandler *parameter_event_handler,
        const rclcpp::Parameter &parameter,
        const std::unordered_map<std::string, rclcpp::ParameterValue> &additional_constraints,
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
            RCLCPP_ERROR(
                m_node->get_logger(),
                "Exception during parameter value GUI initialization for parameter '%s': %s",
                parameter.get_name().c_str(),
                exception.what());
        }

        try
        {
            initialize(additional_constraints);
        }
        catch (const std::exception &exception)
        {
            RCLCPP_ERROR(
                m_node->get_logger(),
                "Exception during parameter value GUI initialization for parameter '%s': %s",
                parameter.get_name().c_str(),
                exception.what());
        }
    }

    template <typename ValueType>
    void ParameterValueGui<ValueType>::render_internal()
    {
        using namespace magic_enum::bitwise_operators;

        std::lock_guard lock(m_mutex);
        sfg_imgui_vendor::DisabledGuard guard((m_flags & ParameterValueGuiFlags::ReadOnly) != ParameterValueGuiFlags::None);

        try
        {
            auto render_value_action = render_value();

            switch (render_value_action)
            {
                case RenderValueAction::ApplyDisplayValue:
                {
                    m_node->set_parameter(rclcpp::Parameter(m_parameter.get_name(), m_display_value));
                    break;
                }
                case RenderValueAction::ResetDisplayValue:
                {
                    m_display_value = m_parameter.get_value<ValueType>();
                    break;
                }
            }
        }
        catch (const std::exception &exception)
        {
            RCLCPP_ERROR_THROTTLE(
                m_node->get_logger(),
                *m_node->get_clock(),
                1000,
                "Exception during parameter value GUI rendering for parameter '%s': %s",
                m_parameter.get_name().c_str(), exception.what());
        }
    }

    template <typename ValueType>
    void ParameterValueGui<ValueType>::parameter_changed_callback(const rclcpp::Parameter &parameter)
    {
        try
        {
            std::lock_guard lock(m_mutex);
            m_parameter = parameter;
            m_display_value = m_parameter.get_value<ValueType>();
        }
        catch (const std::exception &exception)
        {
            RCLCPP_ERROR(
                m_node->get_logger(),
                "Exception during parameter changed callback for parameter '%s': %s",
                parameter.get_name().c_str(),
                exception.what());
        }
    }
}
