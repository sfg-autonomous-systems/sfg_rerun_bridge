#include "sfg_rerun_bridge_core/rerun_visualizer_factory.hpp"

#define STRINGIFY(x) #x

namespace sfg_rerun_bridge_core
{
    std::unique_ptr<pluginlib::ClassLoader<RerunVisualizerPluginBase>> RerunVisualizerFactory::s_plugin_loader = nullptr;
    bool RerunVisualizerFactory::s_initialized = false;

    std::vector<RerunVisualizerFactory::RerunVisualizerInfo> RerunVisualizerFactory::get_available()
    {
        initialize_lazy();
        std::vector<RerunVisualizerInfo> plugins;

        for (const auto &name : s_plugin_loader->getDeclaredClasses())
        {
            auto description = s_plugin_loader->getClassDescription(name);
            plugins.push_back(RerunVisualizerInfo{name, description});
        }
        return plugins;
    }

    void RerunVisualizerFactory::initialize_lazy()
    {
        if (!s_initialized)
        {
            s_plugin_loader = std::make_unique<pluginlib::ClassLoader<RerunVisualizerPluginBase>>(
                STRINGIFY(sfg_rerun_bridge_core),
                STRINGIFY(sfg_rerun_bridge_core::RerunVisualizerPluginBase));
            s_initialized = true;
        }
    }
}

#undef STRINGIFY