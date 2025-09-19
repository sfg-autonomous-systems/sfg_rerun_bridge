#include "sfg_rerun_bridge/gui_elements/ros_parameters/int_parameter.hpp"

namespace sfg_rerun_bridge::gui_elements::ros_parameters
{
    bool IntParameter::render_value()
    {
        return ImGui::InputScalar("##value", ImGuiDataType_S64, &m_display_value);
    }
}