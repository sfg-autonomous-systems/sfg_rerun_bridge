#include "sfg_rerun_bridge_core/visualizer.hpp"

namespace sfg_rerun_bridge_core
{
    template <typename... Args>
    Visualizer::Visualizer(pluginlib::UniquePtr<VisualizerPluginBase> implementation, Args &&...args)
        : m_implementation(std::move(implementation))
    {
        m_implementation->initialize_internal(std::forward<Args>(args)...);
    }
}
