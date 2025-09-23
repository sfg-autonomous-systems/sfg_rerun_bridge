#pragma once

#include <rclcpp/rclcpp.hpp>

#include "sfg_rerun_bridge_gui/parameter_gui.hpp"

namespace sfg_rerun_bridge_gui_plugins
{
    class StringParameterGui : public sfg_rerun_bridge_gui::ParameterGui<std::string>
    {
    public:
        using sfg_rerun_bridge_gui::ParameterGui<std::string>::ParameterGui;

    protected:
        bool render_value() override;
    };
}