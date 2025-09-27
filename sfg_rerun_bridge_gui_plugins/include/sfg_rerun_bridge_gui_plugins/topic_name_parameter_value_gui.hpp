#pragma once

#include <rclcpp/rclcpp.hpp>

#include "sfg_rerun_bridge_gui/parameter_value_gui.hpp"

namespace sfg_rerun_bridge_gui_plugins
{
    class TopicNameParameterValueGui final : public sfg_rerun_bridge_gui::ParameterValueGui<std::string>
    {
    protected:
        void initialize(const std::unordered_map<std::string, rclcpp::ParameterValue> &additional_constraints) override final;
        bool render_value() override final;

    private:
        std::vector<std::string> update_topic_names();

        std::string m_msg_type;
        std::vector<std::string> m_topic_names;
    };
}