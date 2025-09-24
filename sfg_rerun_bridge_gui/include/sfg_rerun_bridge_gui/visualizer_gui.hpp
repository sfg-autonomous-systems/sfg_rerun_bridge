#pragma once

#include <rclcpp/rclcpp.hpp>

#include "sfg_rerun_bridge_gui/gui_element.hpp"

namespace sfg_rerun_bridge_gui
{
    class VisualizerGui : public GuiElement
    {
    public:
        VisualizerGui(
            rclcpp::Node *node,
            rclcpp::ParameterEventHandler *parameter_event_handler,
            const std::string &identifier,
            std::function<void()> remove_callback);

    protected:
        void render_internal() override;

    private:
        struct Node
        {
            std::unique_ptr<GuiElement> m_parameter_value;
            std::map<std::string, Node> m_children;
        };

        void render_node(const std::string &name, Node &node);

        rclcpp::Node *m_node;
        std::string m_identifier;
        std::function<void()> m_remove_callback;
        Node m_root;
    };
}