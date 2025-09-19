#pragma once

#include <rclcpp/rclcpp.hpp>

#include "sfg_rerun_bridge/gui_elements/ros_parameters/parameter.hpp"

namespace sfg_rerun_bridge::gui_elements::ros_parameters
{
    class BoolParameter : public Parameter<bool>
    {
    public:
        using Parameter<bool>::Parameter;

    protected:
        bool render_value() override;
    };
}