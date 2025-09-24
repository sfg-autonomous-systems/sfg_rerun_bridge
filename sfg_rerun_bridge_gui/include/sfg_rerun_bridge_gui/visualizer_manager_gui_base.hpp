#pragma once

#include <atomic>
#include <imgui.h>
#include <mutex>
#include <SDL.h>
#include <SDL_opengl.h>
#include <thread>

namespace sfg_rerun_bridge_gui
{
    class VisualizerManagerGuiBase
    {
    protected:
        VisualizerManagerGuiBase(const std::string &window_name);
        ~VisualizerManagerGuiBase();
        VisualizerManagerGuiBase(const VisualizerManagerGuiBase &) = delete;
        VisualizerManagerGuiBase &operator=(const VisualizerManagerGuiBase &) = delete;
        VisualizerManagerGuiBase(VisualizerManagerGuiBase &&) = default;
        VisualizerManagerGuiBase &operator=(VisualizerManagerGuiBase &&) = default;

        virtual void render() = 0;

        std::recursive_mutex m_mutex;

    private:
        void run();
        void initialize();
        bool poll_events();
        void cleanup();

        std::string m_window_name;
        SDL_Window *m_window;
        SDL_GLContext m_gl_context;
        ImGuiIO *m_io;

        std::thread m_thread;
        std::atomic<bool> m_done;
    };
}