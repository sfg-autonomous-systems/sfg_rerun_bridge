#include "sfg_rerun_bridge_gui_plugins/string_parameter_value_gui.hpp"

#include <imgui/misc/cpp/imgui_stdlib.h>

namespace sfg_rerun_bridge_gui_plugins
{
    StringParameterValueGui::RenderValueAction StringParameterValueGui::render_value()
    {
        auto value_changed = ImGui::InputText("##value", &m_display_value, ImGuiInputTextFlags_EnterReturnsTrue);

        if (ImGui::IsItemDeactivatedAfterEdit() && !value_changed)
        {
            return RenderValueAction::ResetDisplayValue;
        }
        return value_changed ? RenderValueAction::ApplyDisplayValue : RenderValueAction::NoOp;
    }
}

#include <pluginlib/class_list_macros.hpp>

PLUGINLIB_EXPORT_CLASS(sfg_rerun_bridge_gui_plugins::StringParameterValueGui, sfg_rerun_bridge_gui::ParameterValueGuiBase)
