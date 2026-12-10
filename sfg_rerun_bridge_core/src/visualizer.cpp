#include "sfg_rerun_bridge_core/visualizer.hpp"

#include <rclcpp/rclcpp.hpp>

namespace sfg_rerun_bridge_core
{
    Visualizer::~Visualizer()
    {
        m_implementation->cleanup();
    }
}
