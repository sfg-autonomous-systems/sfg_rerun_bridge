#include "sfg_rerun_bridge_core/rerun_visualizer_manager.hpp"

namespace sfg_rerun_bridge_core
{
    template <typename... Args>
    RerunVisualizer *RerunVisualizerManager::create(const std::string &plugin_name, const std::string &identifier, Args &&...args)
    {
        if (m_visualizers.find(identifier) != m_visualizers.end())
        {
            throw std::runtime_error("A visualizer with identifier '" + identifier + "' already exists.");
        }

        pluginlib::UniquePtr<RerunVisualizerPluginBase> plugin;

        {
            std::lock_guard lock(s_mutex);
            plugin = s_plugin_loader->createUniqueInstance(plugin_name);
        }

        if (!plugin)
        {
            throw std::runtime_error("Failed to create instance of plugin '" + plugin_name + "'.");
        }

        m_visualizers.emplace(identifier, std::unique_ptr<RerunVisualizer>(new RerunVisualizer(std::move(plugin), plugin_name, identifier, std::forward<Args>(args)...)));
        return m_visualizers[identifier].get();
    }
}