#pragma once

#include <rclcpp/rclcpp.hpp>

#include "sfg_imgui_vendor/gui_element.hpp"
#include "sfg_rerun_bridge_gui/detail/tree_node.hpp"

namespace sfg_rerun_bridge_gui
{
    class VisualizerGui : public sfg_imgui_vendor::GuiElement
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
        void render_node(const std::string &name, detail::TreeNode<std::unique_ptr<sfg_imgui_vendor::GuiElement>> &node);

        rclcpp::Node *m_node;
        std::string m_identifier;
        std::function<void()> m_remove_callback;
        detail::TreeNode<std::unique_ptr<sfg_imgui_vendor::GuiElement>> m_root;
    };
}