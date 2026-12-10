#pragma once

#include <rclcpp/rclcpp.hpp>

#include "sfg_rerun_bridge_gui/parameter_value_gui.hpp"

namespace sfg_rerun_bridge_gui_plugins
{
    class UnsupportedParameterValueGui final : public sfg_rerun_bridge_gui::ParameterValueGui<bool>
    {
    protected:
        RenderValueAction render_value() override;
    };
}
