#include "sfg_rerun_bridge_core/visualizer_manager.hpp"

namespace sfg_rerun_bridge_core
{
    template <typename... Args>
    Visualizer *VisualizerManager::add(const std::string &plugin_name, const std::string &identifier, Args &&...args)
    {
        std::lock_guard lock(m_mutex);

        if (m_visualizers.find(identifier) != m_visualizers.end())
        {
            throw std::runtime_error("A visualizer with identifier '" + identifier + "' already exists.");
        }

        pluginlib::UniquePtr<VisualizerPluginBase> plugin;

        {
            std::lock_guard lock(s_mutex);
            plugin = s_plugin_loader->createUniqueInstance(plugin_name);
        }

        if (!plugin)
        {
            throw std::runtime_error("Failed to create instance of plugin '" + plugin_name + "'.");
        }

        m_visualizers.emplace(identifier, std::unique_ptr<Visualizer>(new Visualizer(
                                              std::move(plugin),
                                              plugin_name,
                                              identifier,
                                              m_recording_stream,
                                              m_node,
                                              m_parameter_event_handler,
                                              m_tf_buffer,
                                              std::forward<Args>(args)...)));

        for (auto *observer : m_observers)
        {
            observer->add_visualizer_callback(identifier);
        }
        return m_visualizers[identifier].get();
    }
}