#include "sfg_rerun_bridge_gui_plugins/dropdown_parameter_value_gui.hpp"

#include <imgui/misc/cpp/imgui_stdlib.h>

#include "sfg_utils/cpp_utils.hpp"

namespace sfg_rerun_bridge_gui_plugins
{
    void DropdownParameterValueGui::initialize(const std::unordered_map<std::string, rclcpp::ParameterValue> &additional_constraints)
    {
        auto iterator = additional_constraints.find("dropdown_values");

        if (iterator != additional_constraints.end())
        {
            m_dropdown_values = iterator->second.get<std::vector<std::string>>();
        }
    }

    DropdownParameterValueGui::RenderValueAction DropdownParameterValueGui::render_value()
    {
        auto display_index = -1;

        for (size_t index = 0; index < m_dropdown_values.size(); ++index)
        {
            if (m_display_value == m_dropdown_values[index])
            {
                display_index = static_cast<int>(index);
                break;
            }
        }

        // If the current value is not valid, reset it to a valid value.
        if (display_index == -1 && m_dropdown_values.size() > 0)
        {
            m_display_value = m_dropdown_values[display_index = 0];
            return RenderValueAction::ApplyDisplayValue;
        }

        if (display_index == -1)
        {
            return RenderValueAction::NoOp;
        }

        if (ImGui::BeginCombo("##combo", m_display_value.c_str()))
        {
            for (const auto &dropdown_value : m_dropdown_values)
            {
                if (!ImGui::Selectable(dropdown_value.c_str(), dropdown_value == m_display_value))
                {
                    continue;
                }

                m_display_value = dropdown_value;
                ImGui::SetItemDefaultFocus();
                ImGui::EndCombo();
                return RenderValueAction::ApplyDisplayValue;
            }
            ImGui::EndCombo();
        }
        return RenderValueAction::NoOp;
    }
}

#include <pluginlib/class_list_macros.hpp>

PLUGINLIB_EXPORT_CLASS(sfg_rerun_bridge_gui_plugins::DropdownParameterValueGui, sfg_rerun_bridge_gui::ParameterValueGuiBase)
