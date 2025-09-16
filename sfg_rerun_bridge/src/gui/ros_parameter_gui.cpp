#include "sfg_rerun_bridge/gui/ros_parameter_gui.hpp"

#include <imgui.h>
#include <misc/cpp/imgui_stdlib.h>

namespace sfg_rerun_bridge::gui
{
    RosParameterGui::RosParameterGui(
        rclcpp::Node *node,
        rclcpp::ParameterEventHandler *parameter_event_handler,
        const std::string &name,
        const std::string &display_name) : BaseGuiElement(),
                                           m_node(node),
                                           m_parameter_event_handler(parameter_event_handler),
                                           m_display_name(display_name)
    {
        m_parameter_callback_handle = m_parameter_event_handler->add_parameter_callback(
            name,
            std::bind(&RosParameterGui::paramater_changed_callback, this, std::placeholders::_1));

        try
        {
            paramater_changed_callback(m_node->get_parameter(name));
        }
        catch (const std::exception &exception)
        {
            RCLCPP_WARN(m_node->get_logger(), "Parameter '%s' not declared yet.", name.c_str());
        }
    }

    RosParameterGui::~RosParameterGui()
    {
        if (m_parameter_event_handler && m_parameter_callback_handle)
        {
            m_parameter_event_handler->remove_parameter_callback(m_parameter_callback_handle);
        }
    }

    void RosParameterGui::render_internal()
    {
        ImGui::Text("%s", m_display_name.c_str());
        ImGui::SameLine();

        switch (m_parameter.get_type())
        {
        case rclcpp::ParameterType::PARAMETER_BOOL:
            if (auto value = std::get_if<bool>(&m_display_value))
            {
                if (ImGui::InputScalar("##value", ImGuiDataType_Bool, value))
                {
                    m_node->set_parameter(rclcpp::Parameter(m_parameter.get_name(), *value));
                }
            }
            break;
        case rclcpp::ParameterType::PARAMETER_DOUBLE:
            if (auto value = std::get_if<double>(&m_display_value))
            {
                if (ImGui::InputScalar("##value", ImGuiDataType_Double, value))
                {
                    m_node->set_parameter(rclcpp::Parameter(m_parameter.get_name(), *value));
                }
            }
            break;
        case rclcpp::ParameterType::PARAMETER_INTEGER:
            if (auto value = std::get_if<std::int64_t>(&m_display_value))
            {
                if (ImGui::InputScalar("##value", ImGuiDataType_S64, value))
                {
                    m_node->set_parameter(rclcpp::Parameter(m_parameter.get_name(), *value));
                }
            }
            break;
        case rclcpp::ParameterType::PARAMETER_STRING:
            if (auto value = std::get_if<std::string>(&m_display_value))
            {
                if (ImGui::InputText("##value", value, ImGuiInputTextFlags_EnterReturnsTrue))
                {
                    m_node->set_parameter(rclcpp::Parameter(m_parameter.get_name(), *value));
                }
            }
            break;
        default:
        {
            ImGui::Text("Unsupported m_parameter type '%s'.", m_parameter.get_type_name().c_str());
            break;
        }
        }
    }

    void RosParameterGui::paramater_changed_callback(const rclcpp::Parameter &parameter)
    {
        m_parameter = parameter;

        switch (m_parameter.get_type())
        {
        case rclcpp::ParameterType::PARAMETER_BOOL:
        {
            m_display_value = m_parameter.as_bool();
            break;
        }
        case rclcpp::ParameterType::PARAMETER_DOUBLE:
        {
            m_display_value = m_parameter.as_double();
            break;
        }
        case rclcpp::ParameterType::PARAMETER_INTEGER:
        {
            m_display_value = m_parameter.as_int();
            break;
        }
        case rclcpp::ParameterType::PARAMETER_STRING:
        {
            m_display_value = m_parameter.as_string();
            break;
        }
        default:
        {
            throw std::runtime_error("Unsupported m_parameter type '" + m_parameter.get_type_name() + "' for m_parameter '" + m_parameter.get_name() + "'.");
            break;
        }
        }
    }
}