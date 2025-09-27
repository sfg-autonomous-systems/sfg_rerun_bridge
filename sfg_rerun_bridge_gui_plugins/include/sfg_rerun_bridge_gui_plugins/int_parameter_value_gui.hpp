#pragma once

#include <rclcpp/rclcpp.hpp>

#include "sfg_rerun_bridge_gui/parameter_value_gui.hpp"

namespace sfg_rerun_bridge_gui_plugins
{
    class IntParameterValueGui final : public sfg_rerun_bridge_gui::ParameterValueGui<std::int64_t>
    {
    protected:
        bool render_value() override final;
    };
}