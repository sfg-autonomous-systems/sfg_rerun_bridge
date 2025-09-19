#pragma once

#include <rclcpp/rclcpp.hpp>

#include "sfg_rerun_bridge/gui_elements/gui_element.hpp"

namespace sfg_rerun_bridge::gui_elements
{
    class Visualizer : public GuiElement
    {
    public:
        Visualizer(
            rclcpp::Node *node,
            rclcpp::ParameterEventHandler *parameter_event_handler,
            const std::string &identifier);

    protected:
        void render_internal() override;

    private:
        struct Node
        {
            std::unique_ptr<GuiElement> m_parameter;
            std::map<std::string, Node> m_children;
        };

        void render_node(const std::string &name, Visualizer::Node &node);

        rclcpp::Node *m_node;
        std::string m_identifier;
        Node m_root;
    };
}