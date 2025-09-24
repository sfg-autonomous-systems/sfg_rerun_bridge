#pragma once

#include <atomic>
#include <imgui.h>
#include <rclcpp/rclcpp.hpp>
#include <SDL.h>
#include <SDL_opengl.h>
#include <thread>

#include "sfg_rerun_bridge_core/visualizer_manager.hpp"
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

        rclcpp::Node *m_node;
        rclcpp::ParameterEventHandler *m_parameter_event_handler;
        sfg_rerun_bridge_core::VisualizerManager *m_visualizer_manager;
        std::map<std::string, VisualizerGui> m_visualizer_guis;
        std::vector<std::string> m_visualizers_to_remove;
    };
}