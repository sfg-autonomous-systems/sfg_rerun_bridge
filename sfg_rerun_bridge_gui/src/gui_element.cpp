#include "sfg_rerun_bridge_gui/gui_element.hpp"

#include <imgui.h>
#include <uuid.h>

namespace sfg_rerun_bridge_gui
{
    GuiElement::GuiElement()
        : m_uuid(uuids::to_string(uuids::uuid_system_generator{}())) {}

    void GuiElement::render()
    {
        ImGui::PushID(m_uuid.c_str());
        render_internal();
        ImGui::PopID();
    }
}