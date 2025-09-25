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
            rclcpp::ParameterEventHandler *parameter_event_handler,
            tf2_ros::Buffer *tf_buffer);
        ~VisualizerManager();
        VisualizerManager(const VisualizerManager &) = delete;
        VisualizerManager &operator=(const VisualizerManager &) = delete;
        VisualizerManager(VisualizerManager &&) = default;
        VisualizerManager &operator=(VisualizerManager &&) = default;

        template <typename... Args>
        Visualizer *add(const std::string &plugin_name, const std::string &identifier, Args &&...args);

        void remove(const std::string &identifier);
        std::vector<std::string> get_active();
        std::vector<VisualizerInfo> get_available();

        void add_observer(IVisualizerManagerObserver *observer);
        void remove_observer(IVisualizerManagerObserver *observer);

    private:
        static std::unique_ptr<pluginlib::ClassLoader<VisualizerPluginBase>> s_plugin_loader;
        static std::mutex s_mutex;

        std::mutex m_mutex;
        rclcpp::Node *m_node;
        rerun::RecordingStream *m_recording_stream;
        rclcpp::ParameterEventHandler *m_parameter_event_handler;
        tf2_ros::Buffer *m_tf_buffer;
        std::unordered_map<std::string, std::unique_ptr<Visualizer>> m_visualizers;
        std::vector<IVisualizerManagerObserver *> m_observers;
    };
}

#include "sfg_rerun_bridge_core/visualizer_manager.tpp"