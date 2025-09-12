#include "sfg_rerun_bridge_core/rerun_visualizer.hpp"

#include "sfg_rerun_bridge_core/rerun_visualizer_factory.hpp"

#include <rerun/archetypes/clear.hpp>

namespace sfg_rerun_bridge_core
{
    RerunVisualizer::~RerunVisualizer()
    {
        m_implementation->cleanup();
    }

    void RerunVisualizer::clear(bool recursive)
    {
        m_implementation->clear(recursive);
    }
}