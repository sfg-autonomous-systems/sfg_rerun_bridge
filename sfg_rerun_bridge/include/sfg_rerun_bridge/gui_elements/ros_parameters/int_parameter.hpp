#pragma once

#include <rclcpp/rclcpp.hpp>

#include "sfg_rerun_bridge/gui_elements/ros_parameters/parameter.hpp"

namespace sfg_rerun_bridge::gui_elements::ros_parameters
{
    class IntParameter : public Parameter<std::int64_t>
    {
    public:
        using Parameter<std::int64_t>::Parameter;

    protected:
        bool render_value() override;
    };
}