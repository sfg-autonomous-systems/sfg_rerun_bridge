#include "sfg_rerun_bridge_core/visualizer_manager.hpp"

namespace sfg_rerun_bridge_core
{
    template <typename... Args>
    std::string VisualizerManager::add(const std::string &plugin_name, const std::string &identifier, Args &&...args)
    {
        std::lock_guard lock(m_mutex);
        const auto final_identifier = identifier.empty() ? generate_identifier(plugin_name) : identifier;

        if (m_visualizers.find(final_identifier) != m_visualizers.end())
        {
            throw std::runtime_error("A visualizer with identifier '" + final_identifier + "' already exists.");
        }

        auto plugin = m_plugin_loader->createUniqueInstance(plugin_name);

        if (!plugin)
        {
            throw std::runtime_error("Failed to create instance of plugin '" + plugin_name + "'.");
        }

        m_visualizers.emplace(
            final_identifier,
            std::unique_ptr<Visualizer>(new Visualizer(
                std::move(plugin),
                plugin_name,
                final_identifier,
                m_context,
                std::forward<Args>(args)...)));

        for (auto *observer : m_observers)
        {
            observer->add_visualizer_callback(final_identifier);
        }
        return final_identifier;
    }
}
