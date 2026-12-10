#include "sfg_rerun_bridge_core_plugins/tf_tree_visualizer.hpp"

namespace sfg_rerun_bridge_core_plugins
{
    template <size_t Index>
    void TfTreeVisualizer::callback(const tf2_msgs::msg::TFMessage::ConstSharedPtr &msg)
    {
        constexpr bool is_static = Index == 1;
        const std::string topic = is_static ? "tf_static" : "tf";

        if constexpr (is_static)
        {
            // Static transforms hold for all time and their stamps are arbitrary (often 0 or the publisher's start time),
            // so place them at the receive time. They are logged temporally rather than statically so that 'clear()' removes them.
            set_time();
        }

        for (const auto &transform : msg->transforms)
        {
            if constexpr (!is_static)
            {
                set_time(transform.header.stamp.sec, transform.header.stamp.nanosec);
            }

            log(
                topic + "/" + rerun::escape_entity_path_part(transform.child_frame_id),
                rerun::CoordinateFrame(transform.child_frame_id),
                rerun::Transform3D(
                    rerun::components::Translation3D(transform.transform.translation.x, transform.transform.translation.y, transform.transform.translation.z),
                    rerun::Quaternion::from_wxyz(transform.transform.rotation.w, transform.transform.rotation.x, transform.transform.rotation.y, transform.transform.rotation.z))
                    .with_parent_frame(transform.header.frame_id)
                    .with_child_frame(transform.child_frame_id),
                rerun::TransformAxes3D(static_cast<float>(m_axis_length.get())));
        }
    }
}
