#pragma once

#include <rclcpp/rclcpp.hpp>

#include "sfg_rerun_bridge/gui_elements/ros_parameter_gui_element.hpp"

namespace sfg_rerun_bridge::gui_elements
{
    class RerunVisualizerGuiElement : public GuiElement
    {
    public:
        RerunVisualizerGuiElement(
            rclcpp::Node *node,
            rclcpp::ParameterEventHandler *parameter_event_handler,
            const std::string &identifier);

    protected:
        void render_internal() override;

    private:
        struct Node
        {
            std::optional<RosParameterGuiElement> m_parameter;
            std::map<std::string, Node> m_children;
        };

        void render_node(const std::string &name, RerunVisualizerGuiElement::Node &node);
        std::vector<std::string> split_string(const std::string &str, char delimiter);

        rclcpp::Node *m_node;
        std::string m_identifier;
        Node m_root;
    };
}