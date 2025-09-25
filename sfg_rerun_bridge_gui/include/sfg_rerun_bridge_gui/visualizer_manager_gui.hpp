#pragma once

#include <rclcpp/rclcpp.hpp>

#include "sfg_rerun_bridge_core/visualizer_manager.hpp"
#include "sfg_rerun_bridge_gui/detail/tree_node.hpp"
#include "sfg_rerun_bridge_gui/visualizer_manager_gui_base.hpp"
#include "sfg_rerun_bridge_gui/visualizer_gui.hpp"

namespace sfg_rerun_bridge_gui
{
    class VisualizerManagerGui : public VisualizerManagerGuiBase, private sfg_rerun_bridge_core::IVisualizerManagerObserver
    {
    public:
        VisualizerManagerGui(
            rclcpp::Node *node,
            rclcpp::ParameterEventHandler *parameter_event_handler,
            sfg_rerun_bridge_core::VisualizerManager *visualizer_manager);
        ~VisualizerManagerGui();
        VisualizerManagerGui(const VisualizerManagerGui &) = delete;
        VisualizerManagerGui &operator=(const VisualizerManagerGui &) = delete;
        VisualizerManagerGui(VisualizerManagerGui &&) = default;
        VisualizerManagerGui &operator=(VisualizerManagerGui &&) = default;

    protected:
        void render() override;

    private:
        void add_visualizer_callback(const std::string &identifier) override;
        void remove_visualizer_callback(const std::string &identifier) override;
        void render_available_visualizers();
        void render_global_settings();
        void render_active_visualizers();
        bool can_add() const;
        void render_node(const std::string &name, detail::TreeNode<sfg_rerun_bridge_core::VisualizerManager::VisualizerInfo> &node);

        rclcpp::Node *m_node;
        rclcpp::ParameterEventHandler *m_parameter_event_handler;
        sfg_rerun_bridge_core::VisualizerManager *m_visualizer_manager;

        // Members related to the available visualizers GUI.
        detail::TreeNode<sfg_rerun_bridge_core::VisualizerManager::VisualizerInfo> m_root;
        std::string m_new_visualizer_plugin_name;
        std::string m_new_visualizer_identifier;
        bool m_add_pressed;

        // Members related to the active visualizers GUI.
        std::map<std::string, VisualizerGui> m_visualizer_guis;
        std::vector<std::string> m_visualizers_to_remove;
    };
}