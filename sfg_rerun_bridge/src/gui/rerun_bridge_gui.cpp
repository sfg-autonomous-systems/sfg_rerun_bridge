#include "sfg_rerun_bridge/gui/rerun_bridge_gui.hpp"

#include <backends/imgui_impl_sdl2.h>
#include <backends/imgui_impl_opengl3.h>
#include <stdexcept>
#include <stdio.h>

namespace sfg_rerun_bridge::gui
{
    RerunBridgeGui::RerunBridgeGui(
        rclcpp::Node *node,
        rclcpp::ParameterEventHandler *parameter_event_handler) : m_window_name(node->get_name()),
                                                                  m_window(nullptr),
                                                                  m_gl_context(nullptr),
                                                                  m_io(nullptr),
                                                                  m_done(true),
                                                                  m_node(node),
                                                                  m_parameter_event_handler(parameter_event_handler)
    {
        m_done = false;
        m_thread = std::thread(&RerunBridgeGui::run_gui, this);
    }

    RerunBridgeGui::~RerunBridgeGui()
    {
        m_done = true;

        if (m_thread.joinable())
        {
            m_thread.join();
        }
    }

    void RerunBridgeGui::add_visualizer_gui(const std::string &identifier)
    {
        std::lock_guard lock(m_mutex);
        m_rerun_visualizer_guis.try_emplace(identifier, m_node, m_parameter_event_handler, identifier);
    }

    void RerunBridgeGui::remove_visualizer_gui(const std::string &identifier)
    {
        std::lock_guard lock(m_mutex);
        m_rerun_visualizer_guis.erase(identifier);
    }

    void RerunBridgeGui::run_gui()
    {
        initialize_gui();

        ImVec4 clear_color = ImVec4(0.45f, 0.55f, 0.60f, 1.00f);

        while (!m_done)
        {
            m_done = poll_gui_events();

            if (SDL_GetWindowFlags(m_window) & SDL_WINDOW_MINIMIZED)
            {
                SDL_Delay(10);
                continue;
            }

            ImGui_ImplOpenGL3_NewFrame();
            ImGui_ImplSDL2_NewFrame();
            ImGui::NewFrame();

            render_gui();

            ImGui::Render();
            glViewport(0, 0, (int)m_io->DisplaySize.x, (int)m_io->DisplaySize.y);
            glClearColor(clear_color.x * clear_color.w, clear_color.y * clear_color.w, clear_color.z * clear_color.w, clear_color.w);
            glClear(GL_COLOR_BUFFER_BIT);
            ImGui_ImplOpenGL3_RenderDrawData(ImGui::GetDrawData());
            SDL_GL_SwapWindow(m_window);
        }

        cleanup_gui();
    }

    void RerunBridgeGui::initialize_gui()
    {
        SDL_GL_SetAttribute(SDL_GL_CONTEXT_FLAGS, 0);
        SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK, SDL_GL_CONTEXT_PROFILE_CORE);
        SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, 3);
        SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, 0);

        // Create window with graphics context.
        SDL_GL_SetAttribute(SDL_GL_DOUBLEBUFFER, 1);
        SDL_GL_SetAttribute(SDL_GL_DEPTH_SIZE, 24);
        SDL_GL_SetAttribute(SDL_GL_STENCIL_SIZE, 8);

        float main_scale = ImGui_ImplSDL2_GetContentScaleForDisplay(0);
        SDL_WindowFlags window_flags = (SDL_WindowFlags)(SDL_WINDOW_OPENGL | SDL_WINDOW_RESIZABLE | SDL_WINDOW_ALLOW_HIGHDPI);
        m_window = SDL_CreateWindow(m_window_name.c_str(), SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED, (int)(1280 * main_scale), (int)(720 * main_scale), window_flags);

        if (m_window == nullptr)
        {
            throw std::runtime_error("Could not create SDL window: " + std::string(SDL_GetError()));
        }

        m_gl_context = SDL_GL_CreateContext(m_window);

        if (m_gl_context == nullptr)
        {
            throw std::runtime_error("Could not create OpenGL context: " + std::string(SDL_GetError()));
        }

        SDL_GL_MakeCurrent(m_window, m_gl_context);
        SDL_GL_SetSwapInterval(1);

        // Setup Dear ImGui context.
        IMGUI_CHECKVERSION();
        ImGui::CreateContext();
        m_io = &ImGui::GetIO();

        // Setup Dear ImGui style.
        ImGui::StyleColorsDark();

        // Setup scaling.
        ImGuiStyle &style = ImGui::GetStyle();
        style.ScaleAllSizes(main_scale);
        style.FontScaleDpi = main_scale;

        // Setup platform/renderer backends.
        ImGui_ImplSDL2_InitForOpenGL(m_window, m_gl_context);
        ImGui_ImplOpenGL3_Init("#version 130");
    }

    bool RerunBridgeGui::poll_gui_events()
    {
        SDL_Event event;

        while (SDL_PollEvent(&event))
        {
            ImGui_ImplSDL2_ProcessEvent(&event);

            if (event.type == SDL_QUIT)
            {
                return true;
            }

            if (event.type == SDL_WINDOWEVENT && event.window.event == SDL_WINDOWEVENT_CLOSE && event.window.windowID == SDL_GetWindowID(m_window))
            {
                return true;
            }
        }
        return false;
    }

    void RerunBridgeGui::render_gui()
    {
        auto io = ImGui::GetIO();

        ImGui::SetNextWindowPos(ImVec2(0, 0));
        ImGui::SetNextWindowSize(ImVec2(io.DisplaySize.x, io.DisplaySize.y));
        ImGui::Begin("main_window", nullptr, ImGuiWindowFlags_NoTitleBar | ImGuiWindowFlags_NoResize | ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoCollapse | ImGuiWindowFlags_NoSavedSettings);

        if (ImGui::BeginTable("main_layout", 2, ImGuiTableFlags_Borders | ImGuiTableFlags_Resizable))
        {
            ImGui::TableNextColumn();
            ImGui::Text("Active Visualizers");

            {
                std::lock_guard lock(m_mutex);

                for (auto &[identifier, visualizer] : m_rerun_visualizer_guis)
                {
                    visualizer.render();
                }
            }

            ImGui::TableNextColumn();
            ImGui::Text("Available Visualizers");

            ImGui::EndTable();
        }
        ImGui::End();
    }

    void RerunBridgeGui::cleanup_gui()
    {
        ImGui_ImplOpenGL3_Shutdown();
        ImGui_ImplSDL2_Shutdown();
        ImGui::DestroyContext();

        SDL_GL_DeleteContext(m_gl_context);
        SDL_DestroyWindow(m_window);
        SDL_Quit();
    }
}
