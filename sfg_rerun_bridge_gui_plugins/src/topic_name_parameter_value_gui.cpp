#include "sfg_rerun_bridge_gui_plugins/topic_name_parameter_value_gui.hpp"

#include <imgui/misc/cpp/imgui_stdlib.h>

namespace sfg_rerun_bridge_gui_plugins
{
    void TopicNameParameterValueGui::initialize(const std::unordered_map<std::string, rclcpp::ParameterValue> &additional_constraints)
    {
        auto iterator = additional_constraints.find("msg_type");

        if (iterator != additional_constraints.end())
        {
            m_msg_type = iterator->second.get<std::string>();
        }
    }

    TopicNameParameterValueGui::RenderValueAction TopicNameParameterValueGui::render_value()
    {
        if (ImGui::BeginCombo("##combo", m_display_value.c_str()))
        {
            ImGui::SetNextItemWidth(-FLT_MIN);
            auto value_changed = ImGui::InputText("##value", &m_display_value, ImGuiInputTextFlags_EnterReturnsTrue);

            if (ImGui::IsItemDeactivatedAfterEdit() && !value_changed)
            {
                ImGui::EndCombo();
                return RenderValueAction::ResetDisplayValue;
            }

            if (value_changed)
            {
                ImGui::EndCombo();
                return RenderValueAction::ApplyDisplayValue;
            }

            update_topic_names();

            for (const auto &topic_name : m_topic_names)
            {
                if (!ImGui::Selectable(topic_name.c_str(), m_display_value == topic_name))
                {
                    continue;
                }
                m_display_value = topic_name;
                ImGui::SetItemDefaultFocus();
                ImGui::EndCombo();
                return RenderValueAction::ApplyDisplayValue;
            }
            ImGui::EndCombo();
        }
        return RenderValueAction::NoOp;
    }

    void TopicNameParameterValueGui::update_topic_names()
    {
        m_topic_names.clear();

        for (const auto &topic_entry : m_node->get_topic_names_and_types())
        {
            const auto &types = topic_entry.second;

            if (!m_msg_type.empty() && std::find(types.begin(), types.end(), m_msg_type) == types.end())
            {
                continue;
            }
            m_topic_names.push_back(topic_entry.first);
        }
        std::sort(m_topic_names.begin(), m_topic_names.end());
    }
}

#include <pluginlib/class_list_macros.hpp>

PLUGINLIB_EXPORT_CLASS(sfg_rerun_bridge_gui_plugins::TopicNameParameterValueGui, sfg_rerun_bridge_gui::ParameterValueGuiBase)
