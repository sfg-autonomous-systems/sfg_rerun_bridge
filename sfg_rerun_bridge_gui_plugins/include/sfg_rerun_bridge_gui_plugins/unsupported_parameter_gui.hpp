#pragma once

#include <rclcpp/rclcpp.hpp>

#include "sfg_rerun_bridge_gui/parameter_gui.hpp"

namespace sfg_rerun_bridge_gui_plugins
{
    class UnsupportedParameterGui : public sfg_rerun_bridge_gui::ParameterGui<bool>
    {
    public:
        using sfg_rerun_bridge_gui::ParameterGui<bool>::ParameterGui;

    protected:
        bool render_value() override;
    };
}