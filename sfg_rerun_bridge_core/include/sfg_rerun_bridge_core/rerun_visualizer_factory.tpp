#include "sfg_rerun_bridge_core/rerun_visualizer_factory.hpp"

namespace sfg_rerun_bridge_core
{
    template <typename... Args>
    std::unique_ptr<RerunVisualizer> RerunVisualizerFactory::create(const std::string &plugin_name, Args &&...args)
    {
        initialize_lazy();
        auto plugin = s_plugin_loader->createUniqueInstance(plugin_name);

        if (!plugin)
        {
            throw std::runtime_error("Failed to create instance of plugin '" + plugin_name + "'.");
        }

        return std::unique_ptr<RerunVisualizer>(new RerunVisualizer(std::move(plugin), plugin_name, std::forward<Args>(args)...));
    }
}