#include "sfg_rerun_bridge_gui/parameter_tree_gui.hpp"

#include <imgui.h>

#include "sfg_rerun_bridge_gui/parameter_value_gui_factory.hpp"
#include "sfg_utils/cpp_utils.hpp"

namespace sfg_rerun_bridge_gui
{
    ParameterTreeGui::ParameterTreeGui(
        rclcpp::Node *node,
        rclcpp::ParameterEventHandler *parameter_event_handler,
        const std::string &parameter_prefix)
    {
        std::map<std::string, rclcpp::Parameter> parameters;
        node->get_node_parameters_interface()->get_parameters_by_prefix(
            // For some reason a trailing dot will result in no parameters being found.
            parameter_prefix[parameter_prefix.size() - 1] == '.' ? parameter_prefix.substr(0, parameter_prefix.size() - 1) : parameter_prefix,
            parameters);

        for (const auto &[name, parameter] : parameters)
        {
            auto *current_node = &m_tree;
            auto segments = sfg_utils::cpp_utils::split_string(name, ".");

            for (size_t index = 0; index < segments.size(); index++)
            {
                current_node = &current_node->m_children[segments[index]];

                if (index < segments.size() - 1)
                {
                    continue;
                }
                current_node->m_value = ParameterValueGuiFactory::create(node, parameter_event_handler, parameter);
            }
        }
    }

    void ParameterTreeGui::render_internal()
    {
        if (ImGui::BeginTable("##parameter_table", 2, ImGuiTableFlags_BordersInnerV | ImGuiTableFlags_Resizable))
        {
            ImGui::TableSetupColumn("##name", ImGuiTableColumnFlags_WidthFixed, 200.0f);
            ImGui::TableSetupColumn("##value");

            for (const auto &[name, node] : m_tree.m_children)
            {
                render_node(name, node);
            }
            ImGui::EndTable();
        }
    }

    void ParameterTreeGui::render_node(const std::string &name, const TreeNode<std::shared_ptr<sfg_imgui_vendor::GuiElement>> &node) const
    {
        ImGui::TableNextRow();
        ImGui::TableNextColumn();

        // We are rendering some internal node.
        if (!node.m_children.empty())
        {
            bool expanded = ImGui::TreeNodeEx(name.c_str());
            ImGui::TableNextColumn();

            if (expanded)
            {
                for (auto &[child_name, child_node] : node.m_children)
                {
                    render_node(child_name, child_node);
                }
                ImGui::TreePop();
            }
        }
        // For leaf nodes (parameters), use a table to align the widgets.
        else if (node.m_value.has_value())
        {
            ImGui::Indent();
            ImGui::Text("%s", name.c_str());
            ImGui::Unindent();

            ImGui::TableNextColumn();
            ImGui::PushItemWidth(-FLT_MIN);
            node.m_value.value()->render();
        }
    }
}