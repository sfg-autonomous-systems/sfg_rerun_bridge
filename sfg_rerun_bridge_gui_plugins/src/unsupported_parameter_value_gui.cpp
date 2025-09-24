#include "sfg_rerun_bridge_gui_plugins/unsupported_parameter_value_gui.hpp"

namespace sfg_rerun_bridge_gui_plugins
{
    bool UnsupportedParameterValueGui::render_value()
    {
        ImGui::Text("Unsupported parameter type.");
        return false;
    }
}

#include <pluginlib/class_list_macros.hpp>

PLUGINLIB_EXPORT_CLASS(sfg_rerun_bridge_gui_plugins::UnsupportedParameterValueGui, sfg_rerun_bridge_gui::ParameterValueGuiBase)