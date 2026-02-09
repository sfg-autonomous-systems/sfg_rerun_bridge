#include "sfg_rerun_bridge_gui/visualizer_gui.hpp"

#include "sfg_rerun_bridge_gui/parameter_value_gui_factory.hpp"
#include "sfg_rerun_bridge_core/parameter_utils.hpp"
#include "sfg_rerun_bridge_core/constants.hpp"
#include "sfg_utils/cpp_utils.hpp"

#include <imgui/imgui.h>
#include <imgui/misc/cpp/imgui_stdlib.h>

namespace sfg_rerun_bridge_gui
{
    static constexpr auto remove_button_text = "Remove";

    VisualizerGui::VisualizerGui(
        rclcpp::Node *node,
        rclcpp::ParameterEventHandler *parameter_event_handler,
        const std::string &identifier,
        std::function<void()> remove_callback)
        : GuiElement(),
          m_identifier(identifier),
          m_remove_callback(remove_callback),
          m_visualizer_parameter_values_tree(node, parameter_event_handler, sfg_rerun_bridge_core::get_visualizer_parameter_namespace(identifier))
    {
    }

    void VisualizerGui::render_internal()
    {
        ImGui::AlignTextToFramePadding();

        if (ImGui::TreeNodeEx(m_identifier.c_str()))
        {
            ImGui::SameLine();
            ImGui::SetCursorPosX(ImGui::GetCursorPosX() + ImGui::GetContentRegionAvail().x - ImGui::CalcTextSize(remove_button_text).x - 2 * ImGui::GetStyle().FramePadding.x);

            if (ImGui::Button(remove_button_text))
            {
                m_remove_callback();
            }
            m_visualizer_parameter_values_tree.render();
            ImGui::TreePop();
        }
    }
}