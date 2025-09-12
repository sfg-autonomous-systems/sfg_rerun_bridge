#pragma once

#include <atomic>
#include <imgui.h>
#include <string>
#include <thread>
#include <SDL.h>
#include <SDL_opengl.h>

namespace sfg_rerun_bridge
{
    class RerunBridgeBase
    {
    public:
        RerunBridgeBase(const std::string &window_name);
        virtual ~RerunBridgeBase();

    protected:
        virtual void update_gui() = 0;
        virtual void gui_closed_callback() = 0;
        void start_gui();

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