#pragma once

#include <rclcpp/rclcpp.hpp>

#include "sfg_rerun_bridge_gui/parameter_value_gui.hpp"

namespace sfg_rerun_bridge_gui_plugins
{
    class DropdownParameterValueGui final : public sfg_rerun_bridge_gui::ParameterValueGui<std::string>
    {
    public:
        using sfg_rerun_bridge_gui::ParameterValueGui<std::string>::ParameterValueGui;

    protected:
        void initialize(const std::unordered_map<std::string, std::string> &additional_constraints) override final;
        bool render_value() override final;

    private:
        std::vector<std::string> m_dropdown_values;
    };
}