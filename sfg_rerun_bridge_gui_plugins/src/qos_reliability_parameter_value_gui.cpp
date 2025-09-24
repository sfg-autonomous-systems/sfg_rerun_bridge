#include "sfg_rerun_bridge_gui_plugins/qos_reliability_parameter_value_gui.hpp"

#include <misc/cpp/imgui_stdlib.h>

namespace sfg_rerun_bridge_gui_plugins
{
    // These strings must be parsable by rclcpp::detail::apply_qos_overrides:
    // - https://github.com/ros2/rclcpp/blob/humble/rclcpp/include/rclcpp/detail/qos_parameters.hpp#L235-L273
    const std::vector<const char *> QosReliabilityParameterValueGui::s_reliability_policies = {
        "system_default",
        "best_effort",
        "reliable"};

    bool QosReliabilityParameterValueGui::render_value()
    {
        auto display_index = -1;

        for (size_t index = 0; index < s_reliability_policies.size(); ++index)
        {
            if (m_display_value == s_reliability_policies[index])
            {
                display_index = static_cast<int>(index);
                break;
            }
        }

        // If the current value is not valid, reset it to a valid value.
        if (display_index == -1)
        {
            m_display_value = s_reliability_policies[0];
            return true;
        }

        if (ImGui::Combo("##value", &display_index, s_reliability_policies.data(), s_reliability_policies.size()))
        {
            m_display_value = s_reliability_policies[display_index];
            return true;
        }
        return false;
    }
}

#include <pluginlib/class_list_macros.hpp>

PLUGINLIB_EXPORT_CLASS(sfg_rerun_bridge_gui_plugins::QosReliabilityParameterValueGui, sfg_rerun_bridge_gui::ParameterValueGuiBase)