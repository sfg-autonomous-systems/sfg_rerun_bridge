#include "sfg_rerun_bridge_gui/ros_parameters/string_parameter.hpp"

#include <misc/cpp/imgui_stdlib.h>

namespace sfg_rerun_bridge_gui::ros_parameters
{
    bool StringParameter::render_value()
    {
        return ImGui::InputText("##value", &m_display_value, ImGuiInputTextFlags_EnterReturnsTrue);
    }
}