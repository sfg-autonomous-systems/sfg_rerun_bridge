#pragma once

#include <std_msgs/msg/string.hpp>

#include "sfg_rerun_bridge_core/message_visualizer_plugin.hpp"

namespace sfg_rerun_bridge_core_plugins
{
    class RobotDescriptionVisualizer final : public sfg_rerun_bridge_core::MessageVisualizerPlugin<RobotDescriptionVisualizer, std_msgs::msg::String>
    {
    public:
        static inline const std::array<std::string, 1> s_topic_parameter_names = {"robot_description"};

        void callback(const std_msgs::msg::String::ConstSharedPtr &msg);
        void clear() override;
    };
}