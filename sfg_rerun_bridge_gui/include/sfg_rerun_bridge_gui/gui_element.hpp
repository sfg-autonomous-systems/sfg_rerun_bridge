#pragma once

#include <string>

namespace sfg_rerun_bridge_gui
{
    class GuiElement
    {
    public:
        GuiElement();
        virtual ~GuiElement() = default;
        GuiElement(const GuiElement &) = default;
        GuiElement &operator=(const GuiElement &) = default;
        GuiElement(GuiElement &&) = default;
        GuiElement &operator=(GuiElement &&) = default;

        void render();

    protected:
        virtual void render_internal() = 0;

    private:
        std::string m_uuid;
    };
}