#include "sfg_rerun_bridge_core/visualizer.hpp"

#include <rerun/archetypes/clear.hpp>

#include <rclcpp/rclcpp.hpp>

namespace sfg_rerun_bridge_core
{
    Visualizer::~Visualizer()
    {
        m_implementation->cleanup();
    }

    void Visualizer::clear()
    {
        m_implementation->clear();
    }
}