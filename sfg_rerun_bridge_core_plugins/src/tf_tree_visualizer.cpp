#include "sfg_rerun_bridge_core_plugins/tf_tree_visualizer.hpp"

#include <rerun/archetypes/clear.hpp>

namespace sfg_rerun_bridge_core_plugins
{
    void TfTreeVisualizer::initialize()
    {
        m_axis_length.initialize(
            *this,
            "axis_length",
            0.1,
            rcl_interfaces::msg::ParameterDescriptor()
                .set__floating_point_range({rcl_interfaces::msg::FloatingPointRange().set__from_value(0.0).set__to_value(1.0)}));
    }

    void TfTreeVisualizer::callback()
    {
        const auto reference_frame_id = get_reference_frame_id();
        auto &tf_buffer = get_tf_buffer();

        if (!tf_buffer._frameExists(reference_frame_id))
        {
            return;
        }

        if (reference_frame_id != m_old_reference_frame_id)
        {
            clear();
            m_old_reference_frame_id = reference_frame_id;
        }

        m_parent_to_children.clear();
        tf_buffer._getFrameStrings(m_frame_ids);

        for (const auto &frame_id : m_frame_ids)
        {
            std::string parent;

            if (!tf_buffer._getParent(frame_id, tf2::TimePointZero, parent))
            {
                continue;
            }
            m_parent_to_children[parent].push_back(frame_id);
        }
        visualize_tree(get_entity_base_path(), reference_frame_id, reference_frame_id);
    }

    void TfTreeVisualizer::clear()
    {
        rerun_log(get_entity_base_path(), rerun::archetypes::Clear(true));
    }

    void TfTreeVisualizer::visualize_tree(const std::string &entity_path, const std::string &parent_frame_id, const std::string &child_frame_id)
    {
        auto transform = rerun_get_transform(0, 0, child_frame_id, parent_frame_id).with_axis_length(m_axis_length.get());
        rerun_log(entity_path + "/" + child_frame_id, transform);

        for (const auto &grand_child_frame_id : m_parent_to_children[child_frame_id])
        {
            visualize_tree(entity_path + "/" + child_frame_id, child_frame_id, grand_child_frame_id);
        }
    }
}

#include <pluginlib/class_list_macros.hpp>

PLUGINLIB_EXPORT_CLASS(sfg_rerun_bridge_core_plugins::TfTreeVisualizer, sfg_rerun_bridge_core::VisualizerPluginBase)