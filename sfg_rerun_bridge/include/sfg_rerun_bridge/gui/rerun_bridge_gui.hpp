#pragma once

#include <atomic>
#include <imgui.h>
#include <rclcpp/rclcpp.hpp>
#include <string>
#include <SDL.h>
#include <SDL_opengl.h>
#include <thread>

#include "sfg_rerun_bridge/gui/rerun_visualizer_gui.hpp"

namespace sfg_rerun_bridge::gui
{
    class RerunBridgeGui
    {
    public:
        RerunBridgeGui(rclcpp::Node *node, rclcpp::ParameterEventHandler *parameter_event_handler);
        ~RerunBridgeGui();
        RerunBridgeGui(const RerunBridgeGui &) = delete;
        RerunBridgeGui &operator=(const RerunBridgeGui &) = delete;
        RerunBridgeGui(RerunBridgeGui &&) = default;
        RerunBridgeGui &operator=(RerunBridgeGui &&) = default;

        void add_visualizer_gui(const std::string &identifier);
        void remove_visualizer_gui(const std::string &identifier);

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

        rclcpp::Node *m_node;
        rclcpp::ParameterEventHandler *m_parameter_event_handler;
        std::map<std::string, RerunVisualizerGui> m_rerun_visualizer_guis;
    };
}