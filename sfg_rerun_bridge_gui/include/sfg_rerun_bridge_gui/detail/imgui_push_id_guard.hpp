#pragma once

namespace sfg_rerun_bridge_gui::detail
{
    class ImGuiPushIdGuard
    {
    public:
        template <typename... Args>
        ImGuiPushIdGuard(Args &&...args);
        ~ImGuiPushIdGuard();
    };
}

#include "sfg_rerun_bridge_gui/detail/imgui_push_id_guard.tpp"