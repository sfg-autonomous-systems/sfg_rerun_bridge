#pragma once

#include <rclcpp/rclcpp.hpp>

#include "sfg_rerun_bridge_gui/parameter_value_gui.hpp"

namespace sfg_rerun_bridge_gui_plugins
{
    class DoubleParameterValueGui final : public sfg_rerun_bridge_gui::ParameterValueGui<double>
    {
    protected:
        void initialize(const std::unordered_map<std::string, rclcpp::ParameterValue> &additional_constraints) override;
        RenderValueAction render_value() override;

    private:
        std::optional<rcl_interfaces::msg::FloatingPointRange> m_range;
    };
}
