#include "sfg_rerun_bridge_gui_plugins/topic_name_parameter_value_gui.hpp"

#include <misc/cpp/imgui_stdlib.h>

namespace sfg_rerun_bridge_gui_plugins
{
    bool TopicNameParameterValueGui::render_value()
    {
        bool value_changed = false;

        if (ImGui::BeginCombo("##combo", m_display_value.c_str()))
        {
            ImGui::SetNextItemWidth(-FLT_MIN);

            if (ImGui::InputText("##value", &m_display_value, ImGuiInputTextFlags_EnterReturnsTrue))
            {
                value_changed = true;
            }

            m_topic_names.clear();

            for (const auto &topic_entry : m_node->get_topic_names_and_types())
            {
                m_topic_names.push_back(topic_entry.first);
            }
            std::sort(m_topic_names.begin(), m_topic_names.end());

            for (const auto &topic_name : m_topic_names)
            {
                const bool is_selected = (m_display_value == topic_name);

                if (ImGui::Selectable(topic_name.c_str(), is_selected))
                {
                    m_display_value = topic_name;
                    ImGui::SetItemDefaultFocus();
                    ImGui::EndCombo();
                    return true;
                }
                if (is_selected)
                {
                    ImGui::SetItemDefaultFocus();
                }
            }
            ImGui::EndCombo();
        }

        return value_changed;
    }
}

#include <pluginlib/class_list_macros.hpp>

PLUGINLIB_EXPORT_CLASS(sfg_rerun_bridge_gui_plugins::TopicNameParameterValueGui, sfg_rerun_bridge_gui::ParameterValueGuiBase)