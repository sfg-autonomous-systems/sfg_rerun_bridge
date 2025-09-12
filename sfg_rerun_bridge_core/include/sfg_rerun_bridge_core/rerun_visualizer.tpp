#include "sfg_rerun_bridge_core/rerun_visualizer.hpp"

namespace sfg_rerun_bridge_core
{
    template <typename... Args>
    RerunVisualizer::RerunVisualizer(pluginlib::UniquePtr<RerunVisualizerPluginBase> implementation, Args &&...args)
        : m_implementation(std::move(implementation))
    {
        m_implementation->initialize(std::forward<Args>(args)...);
    }
}