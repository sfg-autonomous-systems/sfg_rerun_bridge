#pragma once

#include <pluginlib/class_loader.hpp>
#include <rclcpp/rclcpp.hpp>
#include <rerun.hpp>

#include "sfg_rerun_bridge_core/visualizer.hpp"
#include "sfg_rerun_bridge_core/visualizer_manager_observer.hpp"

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

        VisualizerManager(
            rclcpp::Node *node,
            rerun::RecordingStream *recording_stream,
            rclcpp::ParameterEventHandler *parameter_event_handler);
        VisualizerManager(const VisualizerManager &) = delete;
        VisualizerManager &operator=(const VisualizerManager &) = delete;
        VisualizerManager(VisualizerManager &&) = delete;
        VisualizerManager &operator=(VisualizerManager &&) = delete;
        ~VisualizerManager();

        // Adds a visualizer and returns its identifier. If 'identifier' is empty, one is generated from the
        // plugin's class name.
        template <typename... Args>
        std::string add(const std::string &plugin_name, const std::string &identifier, Args &&...args);

        void remove(const std::string &identifier);
        std::vector<std::string> get_active();
        std::vector<VisualizerInfo> get_available();

        void add_observer(IVisualizerManagerObserver *observer);
        void remove_observer(IVisualizerManagerObserver *observer);

    private:
        std::string generate_identifier(const std::string &plugin_name) const;

        VisualizerPluginContext m_context;
        std::shared_ptr<pluginlib::ClassLoader<VisualizerPluginBase>> m_plugin_loader;
        std::unordered_map<std::string, std::unique_ptr<Visualizer>> m_visualizers;
        std::vector<IVisualizerManagerObserver *> m_observers;
        std::mutex m_mutex;
    };
}

#include "sfg_rerun_bridge_core/visualizer_manager.tpp"
