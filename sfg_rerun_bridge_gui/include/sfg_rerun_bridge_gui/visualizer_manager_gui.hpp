#pragma once

#include <rclcpp/rclcpp.hpp>

#include "sfg_rerun_bridge_core/visualizer_manager.hpp"
#include "sfg_rerun_bridge_gui/parameter_tree_gui.hpp"
#include "sfg_rerun_bridge_gui/tree_node.hpp"
#include "sfg_rerun_bridge_gui/visualizer_gui.hpp"

namespace sfg_rerun_bridge_gui
{
    class VisualizerManagerGui : public sfg_imgui_vendor::GuiElement, private sfg_rerun_bridge_core::IVisualizerManagerObserver
    {
    public:
        VisualizerManagerGui(
            rclcpp::Node *node,
            rclcpp::ParameterEventHandler *parameter_event_handler,
            sfg_rerun_bridge_core::VisualizerManager *visualizer_manager);
        VisualizerManagerGui(const VisualizerManagerGui &) = delete;
        VisualizerManagerGui &operator=(const VisualizerManagerGui &) = delete;
        VisualizerManagerGui(VisualizerManagerGui &&) = delete;
        VisualizerManagerGui &operator=(VisualizerManagerGui &&) = delete;
        ~VisualizerManagerGui();

    protected:
        void render_internal() override;

    private:
        void add_visualizer_callback(const std::string &identifier) override;
        void remove_visualizer_callback(const std::string &identifier) override;
        void render_available_visualizers();
        void render_visualizer_manager();
        void render_active_visualizers();
        void render_available_visualizers_tree(const std::string &name, TreeNode<sfg_rerun_bridge_core::VisualizerManager::VisualizerInfo> &node);
        void process_inputs();
        bool can_add_visualizer() const;

        rclcpp::Node *m_node;
        rclcpp::ParameterEventHandler *m_parameter_event_handler;
        sfg_rerun_bridge_core::VisualizerManager *m_visualizer_manager;
        std::mutex m_mutex;

        // Members related to the available visualizers GUI.
        TreeNode<sfg_rerun_bridge_core::VisualizerManager::VisualizerInfo> m_available_visualizers_tree;
        std::string m_new_visualizer_plugin_name;
        std::string m_new_visualizer_identifier;
        std::string m_new_visualizer_initial_parameters;
        bool m_add_visualizer_request_pending = false;

        // Members related to the visualizer manager parameter values GUI.
        ParameterTreeGui m_visualizer_manager_parameter_values_tree;

        // Members related to the active visualizers GUI.
        std::map<std::string, VisualizerGui> m_visualizer_guis;
        std::vector<std::string> m_visualizers_to_remove;
    };
}
