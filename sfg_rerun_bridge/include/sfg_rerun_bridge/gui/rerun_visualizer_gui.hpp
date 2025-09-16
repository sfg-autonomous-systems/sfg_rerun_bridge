#pragma once

#include <rclcpp/rclcpp.hpp>

#include "sfg_rerun_bridge/gui/ros_parameter_gui.hpp"

namespace sfg_rerun_bridge::gui
{
    class RerunVisualizerGui : public BaseGuiElement
    {
    public:
        RerunVisualizerGui(
            rclcpp::Node *node,
            rclcpp::ParameterEventHandler *parameter_event_handler,
            const std::string &identifier);

    protected:
        void render_internal() override;

    private:
        struct Node
        {
            std::optional<RosParameterGui> m_parameter;
            std::map<std::string, Node> m_children;
        };

        void render_node(const std::string &name, RerunVisualizerGui::Node &node);
        std::vector<std::string> split_string(const std::string &str, char delimiter);

        rclcpp::Node *m_node;
        std::string m_identifier;
        Node m_root;
    };
}