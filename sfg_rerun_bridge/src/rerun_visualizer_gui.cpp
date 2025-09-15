#include "sfg_rerun_bridge/rerun_visualizer_gui.hpp"

#include "sfg_rerun_bridge_core/rerun_bridge_core_constants.hpp"

#include <imgui.h>
#include <misc/cpp/imgui_stdlib.h>

namespace sfg_rerun_bridge
{
    RerunVisualizerGui::RerunVisualizerGui(rclcpp::Node *node, const std::string &identifier) : m_node(node), m_identifier(identifier)
    {
        const auto prefix = sfg_rerun_bridge_core::visualizer_parameters_namespace + m_identifier;
        std::map<std::string, rclcpp::Parameter> parameters;

        if (!m_node->get_node_parameters_interface()->get_parameters_by_prefix(prefix, parameters))
        {
            throw std::runtime_error("Cannot find any parameters for visualizer '" + m_identifier + "'.");
        }

        for (const auto &[name, parameter] : parameters)
        {
            auto *current = &m_root;
            auto segments = split_string(name, '.');

            for (size_t index = 0; index < segments.size(); index++)
            {
                current = &current->m_children[segments[index]];

                if (index < segments.size() - 1)
                {
                    continue;
                }

                current->m_parameter = parameter;

                switch (parameter.get_type())
                {
                case rclcpp::ParameterType::PARAMETER_BOOL:
                {
                    current->m_value = parameter.as_bool();
                    break;
                }
                case rclcpp::ParameterType::PARAMETER_DOUBLE:
                {
                    current->m_value = parameter.as_double();
                    break;
                }
                case rclcpp::ParameterType::PARAMETER_INTEGER:
                {
                    current->m_value = parameter.as_int();
                    break;
                }
                case rclcpp::ParameterType::PARAMETER_STRING:
                {
                    current->m_value = parameter.as_string();
                    break;
                }
                default:
                {
                    throw std::runtime_error("Unsupported parameter type '" + parameter.get_type_name() + "' for parameter '" + parameter.get_name() + "'.");
                    break;
                }
                }
            }
        }
    }

    void RerunVisualizerGui::render()
    {
        ImGui::PushID(this);

        if (ImGui::TreeNodeEx(m_identifier.c_str()))
        {
            for (auto &[name, node] : m_root.m_children)
            {
                render_node(name, node);
            }
            ImGui::TreePop();
        }
        ImGui::PopID();
    }

    void RerunVisualizerGui::render_node(const std::string &name, RerunVisualizerGui::Node &node)
    {
        // We are rendering some internal node.
        if (!node.m_children.empty())
        {
            if (ImGui::TreeNodeEx(name.c_str()))
            {
                for (auto &[child_name, child_node] : node.m_children)
                {
                    render_node(child_name, child_node);
                }
                ImGui::TreePop();
            }
            return;
        }

        // We are rendering a leaf node that contains an actual value.
        auto parameter = node.m_parameter.value();
        auto value_variant = node.m_value.value();

        ImGui::PushID(name.c_str());
        ImGui::Text("%s: ", name.c_str());
        ImGui::SameLine();

        switch (parameter.get_type())
        {
        case rclcpp::ParameterType::PARAMETER_BOOL:
            if (auto value = std::get_if<bool>(&value_variant))
            {
                if (ImGui::InputScalar("##value", ImGuiDataType_Bool, value))
                {
                    m_node->set_parameter(rclcpp::Parameter(parameter.get_name(), *value));
                }
            }
            break;
        case rclcpp::ParameterType::PARAMETER_DOUBLE:
            if (auto value = std::get_if<double>(&value_variant))
            {
                if (ImGui::InputScalar("##value", ImGuiDataType_Double, value))
                {
                    m_node->set_parameter(rclcpp::Parameter(parameter.get_name(), *value));
                }
            }
            break;
        case rclcpp::ParameterType::PARAMETER_INTEGER:
            if (auto value = std::get_if<std::int64_t>(&value_variant))
            {
                if (ImGui::InputScalar("##value", ImGuiDataType_S64, value))
                {
                    m_node->set_parameter(rclcpp::Parameter(parameter.get_name(), *value));
                }
            }
            break;
        case rclcpp::ParameterType::PARAMETER_STRING:
            if (auto value = std::get_if<std::string>(&value_variant))
            {
                if (ImGui::InputText("##value", value, ImGuiInputTextFlags_EnterReturnsTrue))
                {
                    m_node->set_parameter(rclcpp::Parameter(parameter.get_name(), *value));
                }
            }
            break;
        default:
        {
            ImGui::Text("Unsupported parameter type '%s'.", parameter.get_type_name().c_str());
            break;
        }
        }
        ImGui::PopID();
    }

    std::vector<std::string> RerunVisualizerGui::split_string(const std::string &str, char delimiter)
    {
        std::vector<std::string> tokens;
        std::string token;
        std::istringstream tokenStream(str);

        while (std::getline(tokenStream, token, delimiter))
        {
            tokens.push_back(token);
        }
        return tokens;
    }
}