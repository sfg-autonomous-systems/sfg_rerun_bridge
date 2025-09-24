#include "sfg_rerun_bridge_gui/visualizer_manager_gui.hpp"

namespace sfg_rerun_bridge_gui
{
    VisualizerManagerGui::VisualizerManagerGui(
        rclcpp::Node *node,
        rclcpp::ParameterEventHandler *parameter_event_handler,
        sfg_rerun_bridge_core::VisualizerManager *visualizer_manager)
        : VisualizerManagerGuiBase(node->get_name()),
          m_node(node),
          m_parameter_event_handler(parameter_event_handler),
          m_visualizer_manager(visualizer_manager)
    {
        m_visualizer_manager->add_observer(this);
    }

    VisualizerManagerGui::~VisualizerManagerGui()
    {
        {
            std::lock_guard lock(m_mutex);
            m_visualizer_manager->remove_observer(this);
        }
        VisualizerManagerGuiBase::~VisualizerManagerGuiBase();
    }

    void VisualizerManagerGui::add_visualizer_callback(const std::string &identifier)
    {
        std::lock_guard lock(m_mutex);
        m_visualizer_guis.try_emplace(
            identifier,
            m_node,
            m_parameter_event_handler,
            identifier,
            [this, identifier]()
            {
                m_visualizers_to_remove.push_back(identifier);
            });
    }

    void VisualizerManagerGui::remove_visualizer_callback(const std::string &identifier)
    {
        std::lock_guard lock(m_mutex);
        m_visualizer_guis.erase(identifier);
    }

    void VisualizerManagerGui::render()
    {
        auto io = ImGui::GetIO();

        ImGui::SetNextWindowPos(ImVec2(0, 0));
        ImGui::SetNextWindowSize(ImVec2(io.DisplaySize.x, io.DisplaySize.y));
        ImGui::Begin("main_window", nullptr, ImGuiWindowFlags_NoTitleBar | ImGuiWindowFlags_NoResize | ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoCollapse | ImGuiWindowFlags_NoSavedSettings);

        if (ImGui::BeginTable("main_layout", 2, ImGuiTableFlags_Borders | ImGuiTableFlags_Resizable))
        {
            ImGui::TableNextColumn();
            ImGui::Text("Available Visualizers");

            ImGui::TableNextColumn();
            ImGui::Text("Active Visualizers");

            {
                std::lock_guard lock(m_mutex);

                for (auto &[identifier, visualizer_gui] : m_visualizer_guis)
                {
                    visualizer_gui.render();
                }
            }

            ImGui::EndTable();
        }
        ImGui::End();

        {
            std::lock_guard lock(m_mutex);

            for (const auto &identifier : m_visualizers_to_remove)
            {
                m_visualizer_manager->remove(identifier);
            }
            m_visualizers_to_remove.clear();
        }
    }
}
