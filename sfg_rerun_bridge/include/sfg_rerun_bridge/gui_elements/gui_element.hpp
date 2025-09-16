#pragma once

#include <uuid.h>

namespace sfg_rerun_bridge::gui_elements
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