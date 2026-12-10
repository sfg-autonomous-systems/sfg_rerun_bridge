#include "sfg_rerun_bridge_gui_plugins/double_parameter_value_gui.hpp"

#include <limits.h>

namespace sfg_rerun_bridge_gui_plugins
{
    void DoubleParameterValueGui::initialize(const std::unordered_map<std::string, rclcpp::ParameterValue> &additional_constraints)
    {
        auto iterator = additional_constraints.find("min");

        if (iterator != additional_constraints.end())
        {
            m_range = rcl_interfaces::msg::FloatingPointRange();
            m_range->from_value = iterator->second.get<double>();
            m_range->to_value = additional_constraints.at("max").get<double>();
            m_range->step = additional_constraints.at("step").get<double>();
        }
    }

    DoubleParameterValueGui::RenderValueAction DoubleParameterValueGui::render_value()
    {
        if (m_range.has_value())
        {
            auto step = m_range->step != 0.0 ? static_cast<float>(m_range->step) : (m_range->to_value - m_range->from_value) / 1000.0f;

            return ImGui::DragScalar(
                       "##value",
                       ImGuiDataType_Double,
                       &m_display_value,
                       step,
                       &m_range->from_value,
                       &m_range->to_value,
                       "%.3f",
                       ImGuiSliderFlags_AlwaysClamp)
                       ? RenderValueAction::ApplyDisplayValue
                       : RenderValueAction::NoOp;
        }
        return ImGui::InputScalar("##value", ImGuiDataType_Double, &m_display_value) ? RenderValueAction::ApplyDisplayValue : RenderValueAction::NoOp;
    }
}

#include <pluginlib/class_list_macros.hpp>

PLUGINLIB_EXPORT_CLASS(sfg_rerun_bridge_gui_plugins::DoubleParameterValueGui, sfg_rerun_bridge_gui::ParameterValueGuiBase)
