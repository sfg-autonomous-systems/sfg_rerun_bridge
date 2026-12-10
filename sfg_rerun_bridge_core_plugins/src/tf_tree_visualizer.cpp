#include "sfg_rerun_bridge_core_plugins/tf_tree_visualizer.hpp"

namespace sfg_rerun_bridge_core_plugins
{
    void TfTreeVisualizer::initialize()
    {
        m_axis_length.initialize(
            *this,
            "axis_length",
            0.05,
            rcl_interfaces::msg::ParameterDescriptor()
                .set__floating_point_range({rcl_interfaces::msg::FloatingPointRange().set__from_value(0.0).set__to_value(1.0)}));
    }
}

#include <pluginlib/class_list_macros.hpp>

PLUGINLIB_EXPORT_CLASS(sfg_rerun_bridge_core_plugins::TfTreeVisualizer, sfg_rerun_bridge_core::VisualizerPluginBase)
