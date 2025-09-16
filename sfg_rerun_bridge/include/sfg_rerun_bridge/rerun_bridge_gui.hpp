#pragma once

#include <atomic>
#include <imgui.h>
#include <rclcpp/rclcpp.hpp>
#include <string>
#include <SDL.h>
#include <SDL_opengl.h>
#include <thread>

#include "sfg_rerun_bridge/gui_elements/rerun_visualizer_gui_element.hpp"

namespace sfg_rerun_bridge
{
    class RerunBridge;

    class RerunBridgeGui
    {
    public:
        RerunBridgeGui(RerunBridge *bridge, rclcpp::ParameterEventHandler *parameter_event_handler);
        ~RerunBridgeGui();
        RerunBridgeGui(const RerunBridgeGui &) = delete;
        RerunBridgeGui &operator=(const RerunBridgeGui &) = delete;
        RerunBridgeGui(RerunBridgeGui &&) = default;
        RerunBridgeGui &operator=(RerunBridgeGui &&) = default;

        void add_visualizer(const std::string &identifier);
        void remove_visualizer(const std::string &identifier);

    private:
        void run_gui();
        void initialize_gui();
        bool poll_gui_events();
        void render_gui();
        void cleanup_gui();

        std::string m_window_name;
        SDL_Window *m_window;
        SDL_GLContext m_gl_context;
        ImGuiIO *m_io;

        std::mutex m_mutex;
        std::thread m_thread;
        std::atomic<bool> m_done;

        RerunBridge *m_bridge;
        rclcpp::ParameterEventHandler *m_parameter_event_handler;
        std::map<std::string, gui_elements::RerunVisualizerGuiElement> m_rerun_visualizers;
    };
}