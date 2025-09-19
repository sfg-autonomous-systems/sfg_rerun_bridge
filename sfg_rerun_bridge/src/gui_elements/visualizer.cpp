#include "sfg_rerun_bridge/gui_elements/visualizer.hpp"

#include "sfg_rerun_bridge/gui_elements/ros_parameters/parameter_factory.hpp"
#include "sfg_rerun_bridge_core/parameter_utils.hpp"
#include "sfg_rerun_bridge_core/constants.hpp"
#include "sfg_utils/cpp_utils.hpp"

#include <imgui.h>
#include <misc/cpp/imgui_stdlib.h>

namespace sfg_rerun_bridge::gui_elements
{
    Visualizer::Visualizer(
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
            auto segments = sfg_utils::cpp_utils::split_string(name, '.');

            for (size_t index = 0; index < segments.size(); index++)
            {
                current = &current->m_children[segments[index]];

                if (index < segments.size() - 1)
                {
                    continue;
                }
                current->m_parameter = gui_elements::ros_parameters::ParameterFactory::create(m_node, parameter_event_handler, parameter, name);
            }
        }
    }

    void Visualizer::render_internal()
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

    void Visualizer::render_node(const std::string &name, Visualizer::Node &node)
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

        node.m_parameter->render();
    }
}