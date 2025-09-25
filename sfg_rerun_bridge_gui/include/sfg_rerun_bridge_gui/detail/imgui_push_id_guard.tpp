#include "sfg_rerun_bridge_gui/detail/imgui_push_id_guard.hpp"

namespace sfg_rerun_bridge_gui::detail
{
    template <typename... Args>
    ImGuiPushIdGuard::ImGuiPushIdGuard(Args &&...args)
    {
        ImGui::PushID(std::forward<Args>(args)...);
    }

    ImGuiPushIdGuard::~ImGuiPushIdGuard()
    {
        ImGui::PopID();
    }
}