#pragma once

#include <rclcpp/rclcpp.hpp>

#include "sfg_rerun_bridge_gui/parameter_gui.hpp"

namespace sfg_rerun_bridge_gui_plugins
{
    class DoubleParameterGui : public sfg_rerun_bridge_gui::ParameterGui<double>
    {
    public:
        using sfg_rerun_bridge_gui::ParameterGui<double>::ParameterGui;

    protected:
        bool render_value() override;
    };
}