#pragma once

#include <pluginlib/class_loader.hpp>
#include <rclcpp/rclcpp.hpp>
#include <rerun.hpp>

#include "sfg_rerun_bridge_core/visualizer_plugin_base.hpp"

namespace sfg_rerun_bridge_core
{
    class VisualizerManager;

    class Visualizer final
    {
        friend class VisualizerManager;

    public:
        ~Visualizer();
        Visualizer(const Visualizer &) = delete;
        Visualizer &operator=(const Visualizer &) = delete;
        Visualizer(Visualizer &&) = delete;
        Visualizer &operator=(Visualizer &&) = delete;

        void clear(bool recursive = true);

    private:
        template <typename... Args>
        Visualizer(pluginlib::UniquePtr<VisualizerPluginBase> implementation, Args &&...args);

        pluginlib::UniquePtr<VisualizerPluginBase> m_implementation;
    };
}

#include "sfg_rerun_bridge_core/visualizer.tpp"