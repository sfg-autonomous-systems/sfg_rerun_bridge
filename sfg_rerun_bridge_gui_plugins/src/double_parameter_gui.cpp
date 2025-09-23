#include "sfg_rerun_bridge_gui_plugins/double_parameter_gui.hpp"

namespace sfg_rerun_bridge_gui_plugins
{
    bool DoubleParameterGui::render_value()
    {
        return ImGui::InputScalar("##value", ImGuiDataType_Double, &m_display_value);
    }
}

#include <pluginlib/class_list_macros.hpp>

PLUGINLIB_EXPORT_CLASS(sfg_rerun_bridge_gui_plugins::DoubleParameterGui, sfg_rerun_bridge_gui::ParameterGuiBase)