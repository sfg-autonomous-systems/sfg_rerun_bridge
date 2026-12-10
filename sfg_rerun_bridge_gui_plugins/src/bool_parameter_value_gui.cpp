#include "sfg_rerun_bridge_gui_plugins/bool_parameter_value_gui.hpp"

namespace sfg_rerun_bridge_gui_plugins
{
    BoolParameterValueGui::RenderValueAction BoolParameterValueGui::render_value()
    {
        return ImGui::InputScalar("##value", ImGuiDataType_Bool, &m_display_value) ? RenderValueAction::ApplyDisplayValue : RenderValueAction::NoOp;
    }
}

#include <pluginlib/class_list_macros.hpp>

PLUGINLIB_EXPORT_CLASS(sfg_rerun_bridge_gui_plugins::BoolParameterValueGui, sfg_rerun_bridge_gui::ParameterValueGuiBase)
