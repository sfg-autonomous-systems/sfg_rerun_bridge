#include "sfg_rerun_bridge_gui_plugins/double_parameter_value_gui.hpp"

namespace sfg_rerun_bridge_gui_plugins
{
    bool DoubleParameterValueGui::render_value()
    {
        return ImGui::InputScalar("##value", ImGuiDataType_Double, &m_display_value);
    }
}

#include <pluginlib/class_list_macros.hpp>

PLUGINLIB_EXPORT_CLASS(sfg_rerun_bridge_gui_plugins::DoubleParameterValueGui, sfg_rerun_bridge_gui::ParameterValueGuiBase)