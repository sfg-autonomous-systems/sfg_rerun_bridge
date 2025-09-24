#pragma once

#include <rclcpp/rclcpp.hpp>

#include "sfg_rerun_bridge_gui/parameter_value_gui.hpp"

namespace sfg_rerun_bridge_gui_plugins
{
    class TopicNameParameterValueGui final : public sfg_rerun_bridge_gui::ParameterValueGui<std::string>
    {
    public:
        using sfg_rerun_bridge_gui::ParameterValueGui<std::string>::ParameterValueGui;

    protected:
        bool render_value() override;

    private:
        std::vector<std::string> m_topic_names;
    };
}