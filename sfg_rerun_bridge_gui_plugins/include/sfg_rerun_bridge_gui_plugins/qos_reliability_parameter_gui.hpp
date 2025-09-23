#pragma once

#include <rclcpp/rclcpp.hpp>

#include "sfg_rerun_bridge_gui/parameter_gui.hpp"

namespace sfg_rerun_bridge_gui_plugins
{
    class QosReliabilityParameterGui : public sfg_rerun_bridge_gui::ParameterGui<std::string>
    {
    public:
        using sfg_rerun_bridge_gui::ParameterGui<std::string>::ParameterGui;

    protected:
        bool render_value() override;

    private:
        static const std::vector<const char *> s_reliability_policies;
    };
}