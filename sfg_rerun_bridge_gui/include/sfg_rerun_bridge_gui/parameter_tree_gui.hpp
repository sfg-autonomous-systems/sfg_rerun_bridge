#pragma once

#include <pluginlib/class_loader.hpp>
#include <rclcpp/rclcpp.hpp>

#include "sfg_rerun_bridge_gui/parameter_value_gui_factory.hpp"
#include "sfg_rerun_bridge_gui/tree_node.hpp"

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
        void render_node(const std::string &name, const TreeNode<pluginlib::UniquePtr<ParameterValueGuiBase>> &node) const;

        ParameterValueGuiFactory m_factory;
        TreeNode<pluginlib::UniquePtr<ParameterValueGuiBase>> m_tree;
    };
}
