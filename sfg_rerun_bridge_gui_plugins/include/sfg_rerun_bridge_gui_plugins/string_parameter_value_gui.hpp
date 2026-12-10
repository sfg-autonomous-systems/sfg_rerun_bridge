#pragma once

#include <rclcpp/rclcpp.hpp>

#include "sfg_rerun_bridge_gui/parameter_value_gui.hpp"

namespace sfg_rerun_bridge_gui_plugins
{
    class StringParameterValueGui final : public sfg_rerun_bridge_gui::ParameterValueGui<std::string>
    {
    protected:
        RenderValueAction render_value() override;
    };
}
