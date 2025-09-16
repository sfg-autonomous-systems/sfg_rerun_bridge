#include "sfg_rerun_bridge/gui/base_gui_element.hpp"

#include <imgui.h>

namespace sfg_rerun_bridge::gui
{
    BaseGuiElement::BaseGuiElement() : m_uuid(uuids::to_string(uuids::uuid_system_generator{}())) {}

    void BaseGuiElement::render()
    {
        ImGui::PushID(m_uuid.c_str());
        render_internal();
        ImGui::PopID();
    }
}