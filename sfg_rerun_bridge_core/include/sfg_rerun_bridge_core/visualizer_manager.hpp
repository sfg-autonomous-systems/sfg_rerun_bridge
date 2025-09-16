#pragma once

#include <pluginlib/class_loader.hpp>
#include <rclcpp/rclcpp.hpp>

#include "sfg_rerun_bridge_core/visualizer.hpp"

namespace sfg_rerun_bridge_core
{
    class VisualizerManager
    {
    public:
        struct VisualizerInfo
        {
            std::string plugin_name;
            std::string plugin_description;
        };

        VisualizerManager(rclcpp::Node *node);
        ~VisualizerManager();
        VisualizerManager(const VisualizerManager &) = delete;
        VisualizerManager &operator=(const VisualizerManager &) = delete;
        VisualizerManager(VisualizerManager &&) = default;
        VisualizerManager &operator=(VisualizerManager &&) = default;

        template <typename... Args>
        Visualizer *create(const std::string &plugin_name, const std::string &identifier, Args &&...args);

        void destroy(const std::string &identifier);

        std::vector<std::string> get_active() const;
        std::vector<VisualizerInfo> get_available();

    private:
        static std::unique_ptr<pluginlib::ClassLoader<VisualizerPluginBase>> s_plugin_loader;
        static std::mutex s_mutex;

        std::map<std::string, std::unique_ptr<Visualizer>> m_visualizers;
        rclcpp::Node *m_node;
    };
}

#include "sfg_rerun_bridge_core/visualizer_manager.tpp"