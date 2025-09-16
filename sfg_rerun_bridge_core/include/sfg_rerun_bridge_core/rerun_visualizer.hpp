#pragma once

#include <pluginlib/class_loader.hpp>
#include <rclcpp/rclcpp.hpp>
#include <rerun.hpp>

#include "sfg_rerun_bridge_core/rerun_visualizer_plugin_base.hpp"

namespace sfg_rerun_bridge_core
{
    class RerunVisualizerManager;

    class RerunVisualizer
    {
        friend class RerunVisualizerManager;

    public:
        ~RerunVisualizer();
        RerunVisualizer(const RerunVisualizer &) = delete;
        RerunVisualizer &operator=(const RerunVisualizer &) = delete;
        RerunVisualizer(RerunVisualizer &&) = default;
        RerunVisualizer &operator=(RerunVisualizer &&) = default;

        void clear(bool recursive = true);

    private:
        template <typename... Args>
        RerunVisualizer(pluginlib::UniquePtr<RerunVisualizerPluginBase> implementation, Args &&...args);

        pluginlib::UniquePtr<RerunVisualizerPluginBase> m_implementation;
    };
}

#include "sfg_rerun_bridge_core/rerun_visualizer.tpp"