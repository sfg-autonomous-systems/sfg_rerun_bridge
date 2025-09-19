#include "sfg_rerun_bridge/gui_elements/ros_parameters/string_parameter.hpp"

#include <misc/cpp/imgui_stdlib.h>

namespace sfg_rerun_bridge::gui_elements::ros_parameters
{
    bool StringParameter::render_value()
    {
        return ImGui::InputText("##value", &m_display_value, ImGuiInputTextFlags_EnterReturnsTrue);
    }
}