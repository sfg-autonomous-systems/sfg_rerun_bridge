#include "sfg_rerun_bridge_gui_plugins/int_parameter_value_gui.hpp"

namespace sfg_rerun_bridge_gui_plugins
{
    void IntParameterValueGui::initialize(const std::unordered_map<std::string, rclcpp::ParameterValue> &additional_constraints)
    {
        auto iterator = additional_constraints.find("min");

        if (iterator != additional_constraints.end())
        {
            m_range = rcl_interfaces::msg::IntegerRange();
            m_range->from_value = iterator->second.get<std::int64_t>();
            m_range->to_value = additional_constraints.at("max").get<std::int64_t>();
            m_range->step = additional_constraints.at("step").get<std::int64_t>();
        }
    }

    IntParameterValueGui::RenderValueAction IntParameterValueGui::render_value()
    {
        if (m_range.has_value())
        {
            auto step = m_range->step != 0 ? static_cast<float>(m_range->step) : (m_range->to_value - m_range->from_value) / 1000.0f;

            return ImGui::DragScalar(
                       "##value",
                       ImGuiDataType_S64,
                       &m_display_value,
                       step,
                       &m_range->from_value,
                       &m_range->to_value,
                       "%d",
                       ImGuiSliderFlags_AlwaysClamp)
                       ? RenderValueAction::ApplyDisplayValue
                       : RenderValueAction::NoOp;
        }
        return ImGui::InputScalar("##value", ImGuiDataType_S64, &m_display_value) ? RenderValueAction::ApplyDisplayValue : RenderValueAction::NoOp;
    }
}

#include <pluginlib/class_list_macros.hpp>

PLUGINLIB_EXPORT_CLASS(sfg_rerun_bridge_gui_plugins::IntParameterValueGui, sfg_rerun_bridge_gui::ParameterValueGuiBase)
