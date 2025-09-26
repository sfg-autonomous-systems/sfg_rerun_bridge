#include "sfg_rerun_bridge_gui/visualizer_gui.hpp"

#include "sfg_rerun_bridge_gui/parameter_value_gui_factory.hpp"
#include "sfg_rerun_bridge_core/parameter_utils.hpp"
#include "sfg_rerun_bridge_core/constants.hpp"
#include "sfg_utils/cpp_utils.hpp"

#include <imgui.h>
#include <misc/cpp/imgui_stdlib.h>

namespace sfg_rerun_bridge_gui
{
    VisualizerGui::VisualizerGui(
        rclcpp::Node *node,
        rclcpp::ParameterEventHandler *parameter_event_handler,
        const std::string &identifier,
        std::function<void()> remove_callback)
        : m_node(node),
          m_identifier(identifier),
          m_remove_callback(remove_callback)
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
            auto segments = sfg_utils::cpp_utils::split_string(name, ".");

            for (size_t index = 0; index < segments.size(); index++)
            {
                current = &current->m_children[segments[index]];

                if (index < segments.size() - 1)
                {
                    continue;
                }
                current->m_value = ParameterValueGuiFactory::create(m_node, parameter_event_handler, parameter);
            }
        }
    }

    void VisualizerGui::render_internal()
    {
        auto constexpr remove_button_text = "Remove";

        ImGui::AlignTextToFramePadding();
        auto expand = ImGui::TreeNodeEx(m_identifier.c_str());
        ImGui::SameLine();
        ImGui::SetCursorPosX(ImGui::GetCursorPosX() + ImGui::GetContentRegionAvail().x - ImGui::CalcTextSize(remove_button_text).x - ImGui::GetStyle().FramePadding.x * 2);

        if (ImGui::Button(remove_button_text))
        {
            m_remove_callback();
        }

        if (expand)
        {
            if (ImGui::BeginTable("##parameter_table", 2, ImGuiTableFlags_BordersInnerV | ImGuiTableFlags_Resizable))
            {
                ImGui::TableSetupColumn("##name", ImGuiTableColumnFlags_WidthFixed, 200.0f);
                ImGui::TableSetupColumn("##value");

                for (auto &[name, node] : m_root.m_children)
                {
                    render_node(name, node);
                }
                ImGui::EndTable();
            }
            ImGui::TreePop();
        }
    }

    void VisualizerGui::render_node(const std::string &name, detail::TreeNode<std::unique_ptr<sfg_imgui_vendor::GuiElement>> &node)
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