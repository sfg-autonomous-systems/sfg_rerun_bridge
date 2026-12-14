#include "sfg_rerun_bridge_gui/visualizer_manager_gui.hpp"

#include <imgui/imgui.h>
#include <imgui/misc/cpp/imgui_stdlib.h>

#include "sfg_imgui_vendor/disabled_guard.hpp"
#include "sfg_rerun_bridge_core/constants.hpp"
#include "sfg_rerun_bridge_gui/parameter_value_gui_factory.hpp"
#include "sfg_utils/cpp_utils.hpp"
#include "sfg_utils/ros_utils.hpp"

namespace sfg_rerun_bridge_gui
{
    VisualizerManagerGui::VisualizerManagerGui(
        rclcpp::Node *node,
        rclcpp::ParameterEventHandler *parameter_event_handler,
        sfg_rerun_bridge_core::VisualizerManager *visualizer_manager)
        : m_node(node),
          m_parameter_event_handler(parameter_event_handler),
          m_visualizer_manager(visualizer_manager),
          m_visualizer_manager_parameter_values_tree(node, parameter_event_handler, sfg_rerun_bridge_core::constants::visualizer_manager_parameters_namespace)
    {
        // Register this instance as an observer before querying the active visualizers, so that no
        // visualizer added in between is missed.
        m_visualizer_manager->add_observer(this);

        for (const auto &identifier : m_visualizer_manager->get_active())
        {
            add_visualizer_callback(identifier);
        }

        for (const auto &visualizer_info : m_visualizer_manager->get_available())
        {
            auto plugin_name = visualizer_info.plugin_name;
            auto plugin_description = visualizer_info.plugin_description;
            auto *current_node = &m_available_visualizers_tree;
            auto segments = sfg_utils::cpp_utils::split_string(plugin_name, "::");

            for (size_t index = 0; index < segments.size(); index++)
            {
                current_node = &current_node->m_children[segments[index]];

                if (index < segments.size() - 1)
                {
                    continue;
                }
                current_node->m_value = visualizer_info;
            }
        }
    }

    VisualizerManagerGui::~VisualizerManagerGui()
    {
        m_visualizer_manager->remove_observer(this);
    }

    void VisualizerManagerGui::add_visualizer_callback(const std::string &identifier)
    {
        std::lock_guard lock(m_mutex);

        if (m_visualizer_guis.find(identifier) != m_visualizer_guis.end())
        {
            return;
        }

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

        if (m_visualizer_guis.find(identifier) == m_visualizer_guis.end())
        {
            return;
        }
        m_visualizer_guis.erase(identifier);
    }

    void VisualizerManagerGui::render_internal()
    {
        auto io = ImGui::GetIO();
        ImGui::SetNextWindowPos(ImVec2(0, 0));
        ImGui::SetNextWindowSize(io.DisplaySize);
        ImGui::Begin("main_window", nullptr, ImGuiWindowFlags_NoTitleBar | ImGuiWindowFlags_NoResize | ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoCollapse | ImGuiWindowFlags_NoSavedSettings | ImGuiWindowFlags_NoScrollbar);

        if (ImGui::BeginTable("main_layout", 2, ImGuiTableFlags_Borders | ImGuiTableFlags_Resizable | ImGuiTableFlags_SizingStretchSame))
        {
            ImGui::TableNextColumn();
            render_available_visualizers();
            ImGui::TableNextColumn();
            render_visualizer_manager();
            ImGui::Separator();
            render_active_visualizers();
            ImGui::EndTable();
        }
        ImGui::End();

        process_inputs();
    }

    void VisualizerManagerGui::render_available_visualizers()
    {
        const auto new_visualizer_identifier_text_field_height = ImGui::GetTextLineHeight() + 2.0f * ImGui::GetStyle().FramePadding.y;
        const auto new_visualizer_initial_parameters_text_field_height = 4.0f * ImGui::GetTextLineHeight() + 2.0f * ImGui::GetStyle().FramePadding.y;
        const auto footer_height = ImGui::GetStyle().ItemSpacing.y +
                                   ImGui::GetStyle().ItemSpacing.y +
                                   new_visualizer_identifier_text_field_height +
                                   ImGui::GetStyle().ItemSpacing.y +
                                   new_visualizer_initial_parameters_text_field_height +
                                   ImGui::GetStyle().FramePadding.y;

        ImGui::Text("Available Visualizers");
        ImGui::Spacing();
        ImGui::BeginChild("available_visualizers", ImVec2(0, -footer_height), false, ImGuiWindowFlags_HorizontalScrollbar);

        for (auto &[name, node] : m_available_visualizers_tree.m_children)
        {
            render_available_visualizers_tree(name, node);
        }
        ImGui::EndChild();

        ImGui::Separator();
        ImGui::AlignTextToFramePadding();

        constexpr auto add_button_text = "Add";
        auto &style = ImGui::GetStyle();
        auto button_width = ImGui::CalcTextSize(add_button_text).x + 2.0f * style.FramePadding.x;
        auto input_text_width = ImGui::GetContentRegionAvail().x - button_width - style.ItemSpacing.x;
        ImGui::PushItemWidth(input_text_width);
        m_add_visualizer_request_pending |= ImGui::InputTextWithHint("##new_visualizer_identifier", "Identifier (optional)", &m_new_visualizer_identifier, ImGuiInputTextFlags_EnterReturnsTrue);
        ImGui::PopItemWidth();
        ImGui::SameLine();
        {
            sfg_imgui_vendor::DisabledGuard guard(!can_add_visualizer());
            m_add_visualizer_request_pending |= ImGui::Button(add_button_text);
        }
        ImGui::InputTextMultiline(
            "##new_visualizer_initial_parameters",
            &m_new_visualizer_initial_parameters,
            ImVec2(-1.0f, new_visualizer_initial_parameters_text_field_height));
    }

    void VisualizerManagerGui::render_visualizer_manager()
    {
        ImGui::Text("Visualizer Manager");
        ImGui::Spacing();

        if (ImGui::BeginChild("visualizer_manager", ImVec2(0, 0), ImGuiChildFlags_AutoResizeY))
        {
            m_visualizer_manager_parameter_values_tree.render();
        }
        ImGui::EndChild();
    }

    void VisualizerManagerGui::render_active_visualizers()
    {
        ImGui::Text("Active Visualizers");
        ImGui::Spacing();

        if (ImGui::BeginChild("bottom_left_cell"))
        {
            std::lock_guard lock(m_mutex);

            for (auto &[identifier, visualizer_gui] : m_visualizer_guis)
            {
                visualizer_gui.render();
            }
        }
        ImGui::EndChild();
    }

    void VisualizerManagerGui::render_available_visualizers_tree(const std::string &name, TreeNode<sfg_rerun_bridge_core::VisualizerManager::VisualizerInfo> &node)
    {
        // We are rendering some internal node.
        if (!node.m_children.empty())
        {
            bool expanded = ImGui::TreeNodeEx(name.c_str(), ImGuiTreeNodeFlags_DefaultOpen);

            if (expanded)
            {
                for (auto &[child_name, child_node] : node.m_children)
                {
                    render_available_visualizers_tree(child_name, child_node);
                }
                ImGui::TreePop();
            }
        }
        else if (node.m_value.has_value())
        {
            ImGui::Indent();

            if (ImGui::Selectable(name.c_str(), m_new_visualizer_plugin_name == node.m_value->plugin_name, ImGuiSelectableFlags_AllowDoubleClick))
            {
                m_new_visualizer_plugin_name = node.m_value->plugin_name;

                // A double-click adds the plugin with a generated identifier and without initial
                // parameters, so it clears the identifier and initial parameters fields first.
                if (ImGui::IsMouseDoubleClicked(ImGuiMouseButton_Left))
                {
                    m_new_visualizer_identifier.clear();
                    m_new_visualizer_initial_parameters.clear();
                    m_add_visualizer_request_pending = true;
                }
            }

            if (ImGui::IsItemHovered(ImGuiHoveredFlags_AllowWhenDisabled) && !node.m_value->plugin_description.empty())
            {
                ImGui::SetTooltip("%s", node.m_value->plugin_description.c_str());
            }
            ImGui::Unindent();
        }
    }

    void VisualizerManagerGui::process_inputs()
    {
        if (m_add_visualizer_request_pending && can_add_visualizer())
        {
            try
            {
                m_visualizer_manager->add(m_new_visualizer_plugin_name, m_new_visualizer_identifier, sfg_utils::ros_utils::parse_parameters(m_new_visualizer_initial_parameters));
                m_new_visualizer_plugin_name.clear();
                m_new_visualizer_identifier.clear();
                m_new_visualizer_initial_parameters.clear();
            }
            catch (const std::exception &exception)
            {
                const auto identifier_description = m_new_visualizer_identifier.empty() ? std::string() : " with identifier '" + m_new_visualizer_identifier + "'";
                RCLCPP_ERROR(
                    m_node->get_logger(),
                    "Could not add visualizer '%s'%s: %s",
                    m_new_visualizer_plugin_name.c_str(),
                    identifier_description.c_str(),
                    exception.what());
            }
        }
        m_add_visualizer_request_pending = false;

        for (const auto &identifier : m_visualizers_to_remove)
        {
            m_visualizer_manager->remove(identifier);
        }
        m_visualizers_to_remove.clear();
    }

    bool VisualizerManagerGui::can_add_visualizer() const
    {
        return !m_new_visualizer_plugin_name.empty();
    }
}
