#include "sfg_rerun_bridge/gui_elements/ros_parameters/bool_parameter.hpp"

namespace sfg_rerun_bridge::gui_elements::ros_parameters
{
    bool BoolParameter::render_value()
    {
        return ImGui::InputScalar("##value", ImGuiDataType_Bool, &m_display_value);
    }
}