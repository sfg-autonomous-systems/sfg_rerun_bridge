#include "sfg_rerun_bridge_gui_plugins/topic_name_parameter_value_gui.hpp"

#include <misc/cpp/imgui_stdlib.h>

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

    bool TopicNameParameterValueGui::render_value()
    {
        if (ImGui::BeginCombo("##combo", m_display_value.c_str()))
        {
            ImGui::SetNextItemWidth(-FLT_MIN);

            if (ImGui::InputText("##value", &m_display_value, ImGuiInputTextFlags_EnterReturnsTrue))
            {
                ImGui::EndCombo();
                return true;
            }

            m_topic_names = update_topic_names();

            for (const auto &topic_name : m_topic_names)
            {
                if (!ImGui::Selectable(topic_name.c_str(), m_display_value == topic_name))
                {
                    continue;
                }

                m_display_value = topic_name;
                ImGui::SetItemDefaultFocus();
                ImGui::EndCombo();
                return true;
            }
            ImGui::EndCombo();
        }
        return false;
    }

    std::vector<std::string> TopicNameParameterValueGui::update_topic_names()
    {
        std::vector<std::string> topic_names;

        for (const auto &topic_entry : m_node->get_topic_names_and_types())
        {
            const auto &types = topic_entry.second;

            if (!m_msg_type.empty() && std::find(types.begin(), types.end(), m_msg_type) == types.end())
            {
                continue;
            }

            if (topic_entry.first == m_display_value)
            {
                continue;
            }

            m_topic_names.push_back(topic_entry.first);
        }
        std::sort(m_topic_names.begin(), m_topic_names.end());

        return topic_names;
    }
}

#include <pluginlib/class_list_macros.hpp>

PLUGINLIB_EXPORT_CLASS(sfg_rerun_bridge_gui_plugins::TopicNameParameterValueGui, sfg_rerun_bridge_gui::ParameterValueGuiBase)