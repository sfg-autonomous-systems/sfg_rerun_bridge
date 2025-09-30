#include "sfg_rerun_bridge_core_plugins/robot_description_visualizer.hpp"

#include <rerun/archetypes/clear.hpp>

namespace sfg_rerun_bridge_core_plugins
{
    void RobotDescriptionVisualizer::callback(const std_msgs::msg::String::ConstSharedPtr &msg)
    {
        (void)msg;

        // ToDo: Implement this.
    }

    void RobotDescriptionVisualizer::clear()
    {
        // ToDo: Implement this.
    }
}

#include <pluginlib/class_list_macros.hpp>

PLUGINLIB_EXPORT_CLASS(sfg_rerun_bridge_core_plugins::RobotDescriptionVisualizer, sfg_rerun_bridge_core::VisualizerPluginBase)