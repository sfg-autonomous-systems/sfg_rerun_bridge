#pragma once

#include <pluginlib/class_loader.hpp>
#include <rclcpp/rclcpp.hpp>
#include <rerun.hpp>

#include "sfg_rerun_bridge_core/rerun_visualizer_plugin_base.hpp"

namespace sfg_rerun_bridge_core
{
    class RerunVisualizerFactory;

    class RerunVisualizer
    {
        friend class RerunVisualizerFactory;

    public:
        ~RerunVisualizer();
        void clear(bool recursive = true);

    private:
        template <typename... Args>
        RerunVisualizer(pluginlib::UniquePtr<RerunVisualizerPluginBase> implementation, Args &&...args);

        pluginlib::UniquePtr<RerunVisualizerPluginBase> m_implementation;
    };
}

#include "sfg_rerun_bridge_core/rerun_visualizer.tpp"