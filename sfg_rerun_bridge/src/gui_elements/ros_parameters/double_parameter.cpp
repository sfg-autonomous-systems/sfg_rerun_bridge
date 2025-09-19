#include "sfg_rerun_bridge/gui_elements/ros_parameters/double_parameter.hpp"

namespace sfg_rerun_bridge::gui_elements::ros_parameters
{
    bool DoubleParameter::render_value()
    {
        return ImGui::InputScalar("##value", ImGuiDataType_Double, &m_display_value);
    }
}