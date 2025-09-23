#pragma once

#include <rclcpp/rclcpp.hpp>

#include "sfg_rerun_bridge_gui/parameter_gui.hpp"

namespace sfg_rerun_bridge_gui_plugins
{
    class IntParameterGui : public sfg_rerun_bridge_gui::ParameterGui<std::int64_t>
    {
    public:
        using sfg_rerun_bridge_gui::ParameterGui<std::int64_t>::ParameterGui;

    protected:
        bool render_value() override;
    };
}