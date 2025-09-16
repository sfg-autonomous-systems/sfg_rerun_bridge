#include "sfg_rerun_bridge/gui_elements/rerun_visualizer_gui_element.hpp"

#include "sfg_rerun_bridge_core/parameter_utils.hpp"
#include "sfg_rerun_bridge_core/rerun_bridge_core_constants.hpp"

#include <imgui.h>
#include <misc/cpp/imgui_stdlib.h>

namespace sfg_rerun_bridge::gui_elements
{
    RerunVisualizerGuiElement::RerunVisualizerGuiElement(
        rclcpp::Node *node,
        rclcpp::ParameterEventHandler *parameter_event_handler,
        const std::string &identifier) : m_node(node),
                                         m_identifier(identifier)
    {
        const auto prefix = sfg_rerun_bridge_core::get_visualizer_parameter_namespace(m_identifier);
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
                current->m_parameter.emplace(m_node, parameter_event_handler, parameter.get_name(), name);
            }
        }
    }

    void RerunVisualizerGuiElement::render_internal()
    {
        if (ImGui::TreeNodeEx(m_identifier.c_str()))
        {
            for (auto &[name, node] : m_root.m_children)
            {
                render_node(name, node);
            }
            ImGui::TreePop();
        }
    }

    void RerunVisualizerGuiElement::render_node(const std::string &name, RerunVisualizerGuiElement::Node &node)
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

        node.m_parameter.value().render();
    }

    std::vector<std::string> RerunVisualizerGuiElement::split_string(const std::string &str, char delimiter)
    {
        std::vector<std::string> tokens;
        std::string_view view(str);
        size_t start = 0;
        size_t end;

        while ((end = view.find(delimiter, start)) != std::string_view::npos)
        {
            tokens.emplace_back(view.substr(start, end - start));
            start = end + 1;
        }
        tokens.emplace_back(view.substr(start));

        return tokens;
    }
}