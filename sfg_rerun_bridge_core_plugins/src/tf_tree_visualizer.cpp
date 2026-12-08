#include "sfg_rerun_bridge_core_plugins/tf_tree_visualizer.hpp"

#include <rerun/archetypes/clear.hpp>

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
        log_timestamp();
        log_tree(get_entity_base_path(), reference_frame_id, reference_frame_id);
    }

    void TfTreeVisualizer::clear()
    {
        log_timestamp();

        for (const auto &entity_path : m_logged_entity_paths)
        {
            log(entity_path, rerun::Clear::FLAT);
        }
        m_logged_entity_paths.clear();
    }

    void TfTreeVisualizer::log_tree(std::string entity_path, const std::string &parent_frame_id, const std::string &child_frame_id)
    {
        entity_path += "/" + get_child_entity_name(parent_frame_id, child_frame_id);
        log(entity_path,
            get_transform(0, 0, child_frame_id, parent_frame_id),
            rerun::TransformAxes3D(static_cast<float>(m_axis_length.get())));
        m_logged_entity_paths.insert(entity_path);

        for (const auto &grand_child_frame_id : m_parent_to_children[child_frame_id])
        {
            log_tree(entity_path, child_frame_id, grand_child_frame_id);
        }
    }

    std::string TfTreeVisualizer::get_child_entity_name(const std::string &parent_frame_id, const std::string &child_frame_id)
    {
        // If the child frame id is the same as the reference frame id, we just return it as is.
        // We can check for this by comparing the parent and child frame ids, since the reference frame id is
        // always the parent frame id in the first call to log_tree.
        if (child_frame_id == parent_frame_id)
        {
            return child_frame_id;
        }

        // If we have a tf prefix as part of our frame ids, e.g. when using a robot state publisher with
        // a frame_prefix in a multi robot setup, we would end up with entity paths like:
        //
        // - /map/robot1/base/robot1/left_hip/robot1/left_thigh/robot1/left_calf/...
        //
        // To avoid this, we strip the common prefix from the child frame id if the parent frame id has the same prefix.
        auto parent_slash_index = parent_frame_id.find_first_of('/');
        auto child_slash_index = child_frame_id.find_first_of('/');

        if (parent_slash_index == std::string::npos || child_slash_index == std::string::npos)
        {
            return child_frame_id;
        }

        if (parent_frame_id.substr(0, parent_slash_index) == child_frame_id.substr(0, child_slash_index))
        {
            return child_frame_id.substr(child_slash_index + 1);
        }
        return child_frame_id;
    }
}

#include <pluginlib/class_list_macros.hpp>

PLUGINLIB_EXPORT_CLASS(sfg_rerun_bridge_core_plugins::TfTreeVisualizer, sfg_rerun_bridge_core::VisualizerPluginBase)