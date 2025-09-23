#include "sfg_rerun_bridge_gui_plugins/bool_parameter_gui.hpp"

namespace sfg_rerun_bridge_gui_plugins
{
    bool BoolParameterGui::render_value()
    {
        return ImGui::InputScalar("##value", ImGuiDataType_Bool, &m_display_value);
    }
}

#include <pluginlib/class_list_macros.hpp>

PLUGINLIB_EXPORT_CLASS(sfg_rerun_bridge_gui_plugins::BoolParameterGui, sfg_rerun_bridge_gui::ParameterGuiBase)