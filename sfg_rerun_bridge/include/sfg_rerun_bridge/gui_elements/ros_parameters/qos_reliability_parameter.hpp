#pragma once

#include <rclcpp/rclcpp.hpp>

#include "sfg_rerun_bridge/gui_elements/ros_parameters/parameter.hpp"

namespace sfg_rerun_bridge::gui_elements::ros_parameters
{
    class QosReliabilityParameter : public Parameter<std::string>
    {
    public:
        using Parameter<std::string>::Parameter;

    protected:
        bool render_value() override;

    private:
        static const std::vector<const char *> s_reliability_policies;
    };
}