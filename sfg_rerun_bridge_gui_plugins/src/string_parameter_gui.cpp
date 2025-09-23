#include "sfg_rerun_bridge_gui_plugins/string_parameter_gui.hpp"

#include <misc/cpp/imgui_stdlib.h>

namespace sfg_rerun_bridge_gui_plugins
{
    bool StringParameterGui::render_value()
    {
        return ImGui::InputText("##value", &m_display_value, ImGuiInputTextFlags_EnterReturnsTrue);
    }
}

#include <pluginlib/class_list_macros.hpp>

PLUGINLIB_EXPORT_CLASS(sfg_rerun_bridge_gui_plugins::StringParameterGui, sfg_rerun_bridge_gui::ParameterGuiBase)