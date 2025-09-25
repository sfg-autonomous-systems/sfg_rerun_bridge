#pragma once

namespace sfg_rerun_bridge_gui::detail
{
    class ImGuiDisabledGuard
    {
    public:
        ImGuiDisabledGuard(bool condition = true);
        ~ImGuiDisabledGuard();

    private:
        bool m_condition;
    };
}