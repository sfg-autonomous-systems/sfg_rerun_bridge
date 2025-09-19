#pragma once

#include <rclcpp/rclcpp.hpp>

#include "sfg_rerun_bridge/gui_elements/ros_parameters/parameter.hpp"

namespace sfg_rerun_bridge::gui_elements::ros_parameters
{
    class DoubleParameter : public Parameter<double>
    {
    public:
        using Parameter<double>::Parameter;

    protected:
        bool render_value() override;
    };
}