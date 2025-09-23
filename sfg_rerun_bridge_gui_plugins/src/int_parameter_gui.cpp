#include "sfg_rerun_bridge_gui_plugins/int_parameter_gui.hpp"

namespace sfg_rerun_bridge_gui_plugins
{
    bool IntParameterGui::render_value()
    {
        return ImGui::InputScalar("##value", ImGuiDataType_S64, &m_display_value);
    }
}

#include <pluginlib/class_list_macros.hpp>

PLUGINLIB_EXPORT_CLASS(sfg_rerun_bridge_gui_plugins::IntParameterGui, sfg_rerun_bridge_gui::ParameterGuiBase)