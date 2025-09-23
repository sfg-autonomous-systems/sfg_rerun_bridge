#include "sfg_rerun_bridge_core_plugins/tf_tree_visualizer.hpp"

#include <rerun/archetypes/clear.hpp>

namespace sfg_rerun_bridge_core_plugins
{
    void TfTreeVisualizer::callback()
    {
        // ToDo: Implement this.
    }

    void TfTreeVisualizer::clear(bool recursive)
    {
        rerun_log(get_entity_base_path(), rerun::archetypes::Clear(recursive));
    }
}

#include <pluginlib/class_list_macros.hpp>

PLUGINLIB_EXPORT_CLASS(sfg_rerun_bridge_core_plugins::TfTreeVisualizer, sfg_rerun_bridge_core::VisualizerPluginBase)