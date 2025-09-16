#pragma once

#include <uuid.h>

namespace sfg_rerun_bridge::gui
{
    class BaseGuiElement
    {
    public:
        BaseGuiElement();
        virtual ~BaseGuiElement() = default;
        BaseGuiElement(const BaseGuiElement &) = default;
        BaseGuiElement &operator=(const BaseGuiElement &) = default;
        BaseGuiElement(BaseGuiElement &&) = default;
        BaseGuiElement &operator=(BaseGuiElement &&) = default;

        void render();

    protected:
        virtual void render_internal() = 0;

    private:
        std::string m_uuid;
    };
}