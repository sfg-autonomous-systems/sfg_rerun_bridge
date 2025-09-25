#include "sfg_rerun_bridge_gui/detail/imgui_disabled_guard.hpp"

#include <imgui.h>

namespace sfg_rerun_bridge_gui::detail
{
    ImGuiDisabledGuard::ImGuiDisabledGuard(bool condition) : m_condition(condition)
    {
        if (m_condition)
        {
            ImGui::BeginDisabled();
        }
    }

    ImGuiDisabledGuard::~ImGuiDisabledGuard()
    {
        if (m_condition)
        {
            ImGui::EndDisabled();
        }
    }
}