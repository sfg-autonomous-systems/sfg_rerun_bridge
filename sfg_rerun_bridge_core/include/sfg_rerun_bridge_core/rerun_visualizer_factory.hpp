#pragma once

#include <pluginlib/class_loader.hpp>

#include "sfg_rerun_bridge_core/rerun_visualizer.hpp"

namespace sfg_rerun_bridge_core
{
    class RerunVisualizerFactory
    {
    public:
        struct RerunVisualizerInfo
        {
            std::string name;
            std::string description;
        };

        template <typename... Args>
        static std::unique_ptr<RerunVisualizer> create(const std::string &plugin_name, Args &&...args);

        static std::vector<RerunVisualizerInfo> get_available();

    private:
        static void initialize_lazy();

        static std::unique_ptr<pluginlib::ClassLoader<RerunVisualizerPluginBase>> s_plugin_loader;
        static bool s_initialized;
    };
}

#include "sfg_rerun_bridge_core/rerun_visualizer_factory.tpp"