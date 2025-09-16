#pragma once

#include <pluginlib/class_loader.hpp>
#include <rclcpp/rclcpp.hpp>

#include "sfg_rerun_bridge_core/rerun_visualizer.hpp"

namespace sfg_rerun_bridge_core
{
    class RerunVisualizerManager
    {
    public:
        struct RerunVisualizerInfo
        {
            std::string plugin_name;
            std::string plugin_description;
        };

        RerunVisualizerManager(rclcpp::Node *node);
        ~RerunVisualizerManager();
        RerunVisualizerManager(const RerunVisualizerManager &) = delete;
        RerunVisualizerManager &operator=(const RerunVisualizerManager &) = delete;
        RerunVisualizerManager(RerunVisualizerManager &&) = default;
        RerunVisualizerManager &operator=(RerunVisualizerManager &&) = default;

        template <typename... Args>
        RerunVisualizer *create(const std::string &plugin_name, const std::string &identifier, Args &&...args);

        void destroy(const std::string &identifier);

        std::vector<std::string> get_active() const;
        std::vector<RerunVisualizerInfo> get_available();

    private:
        static std::unique_ptr<pluginlib::ClassLoader<RerunVisualizerPluginBase>> s_plugin_loader;
        static std::mutex s_mutex;

        std::map<std::string, std::unique_ptr<RerunVisualizer>> m_visualizers;
        rclcpp::Node *m_node;
    };
}

#include "sfg_rerun_bridge_core/rerun_visualizer_manager.tpp"