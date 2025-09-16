#include "sfg_rerun_bridge/gui_elements/gui_element.hpp"

#include <imgui.h>

namespace sfg_rerun_bridge::gui_elements
{
    GuiElement::GuiElement() : m_uuid(uuids::to_string(uuids::uuid_system_generator{}())) {}

    void GuiElement::render()
    {
        ImGui::PushID(m_uuid.c_str());
        render_internal();
        ImGui::PopID();
    }
}