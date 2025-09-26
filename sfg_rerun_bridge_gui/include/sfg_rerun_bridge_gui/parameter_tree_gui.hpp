#pragma once

#include <rclcpp/rclcpp.hpp>

#include "sfg_rerun_bridge_gui/tree_node.hpp"
#include "sfg_imgui_vendor/gui_element.hpp"

namespace sfg_rerun_bridge_gui
{
    class ParameterTreeGui : public sfg_imgui_vendor::GuiElement
    {
    public:
        ParameterTreeGui(
            rclcpp::Node *node,
            rclcpp::ParameterEventHandler *parameter_event_handler,
            const std::string &parameter_prefix);

    protected:
        void render_internal() override;

    private:
        void render_node(const std::string &name, const TreeNode<std::shared_ptr<sfg_imgui_vendor::GuiElement>> &node) const;

        TreeNode<std::shared_ptr<sfg_imgui_vendor::GuiElement>> m_tree;
    };
}