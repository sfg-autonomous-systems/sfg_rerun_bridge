#include "sfg_rerun_bridge_core_plugins/intensity_camera_visualizer.hpp"

#include <cv_bridge/cv_bridge.hpp>
#include <eigen3/Eigen/Core>

namespace sfg_rerun_bridge_core_plugins
{
    message_filters::sync_policies::ExactTime<sensor_msgs::msg::CameraInfo, sensor_msgs::msg::Image> IntensityCameraVisualizer::create_sync_policy(std::uint32_t queue_size)
    {
        return message_filters::sync_policies::ExactTime<sensor_msgs::msg::CameraInfo, sensor_msgs::msg::Image>(queue_size);
    }

    void IntensityCameraVisualizer::initialize()
    {
        m_image_plane_distance.initialize(
            *this,
            "image_plane_distance",
            0.25,
            rcl_interfaces::msg::ParameterDescriptor()
                .set__description("The distance in world units from the camera origin to the image plane when the image is shown in a 3D view. This is only used for visualization.")
                .set__floating_point_range({rcl_interfaces::msg::FloatingPointRange().set__from_value(0.0).set__to_value(10.0)}));
    }

    // Implementation based on https://github.com/rerun-io/cpp-example-ros2-bridge/blob/main/rerun_bridge/src/rerun_bridge/rerun_ros_interface.cpp.
    void IntensityCameraVisualizer::callback(const sensor_msgs::msg::CameraInfo::ConstSharedPtr &camera_info_msg, const sensor_msgs::msg::Image::ConstSharedPtr &intensity_image_msg)
    {
        Eigen::Matrix3f camera_intrinsics = Eigen::Map<const Eigen::Matrix<double, 3, 3, Eigen::RowMajor>>(camera_info_msg->k.data()).cast<float>();
        auto intensity_image = cv_bridge::toCvCopy(intensity_image_msg, "bgr8")->image;

        set_time(camera_info_msg->header.stamp.sec, camera_info_msg->header.stamp.nanosec);
        log("",
            rerun::Pinhole(rerun::encodings::Mat3x3(camera_intrinsics.data()))
                .with_resolution(static_cast<std::int32_t>(camera_info_msg->width), static_cast<std::int32_t>(camera_info_msg->height))
                .with_parent_frame(camera_info_msg->header.frame_id)
                .with_image_plane_distance(static_cast<float>(m_image_plane_distance.get())),
            rerun::Image::from_rgb24(
                rerun::Collection<std::uint8_t>::borrow(reinterpret_cast<std::uint8_t *>(intensity_image.data), intensity_image.total() * intensity_image.channels()),
                rerun::WidthHeight(static_cast<std::uint32_t>(intensity_image.cols), static_cast<std::uint32_t>(intensity_image.rows))));
    }
}

#include <pluginlib/class_list_macros.hpp>

PLUGINLIB_EXPORT_CLASS(sfg_rerun_bridge_core_plugins::IntensityCameraVisualizer, sfg_rerun_bridge_core::VisualizerPluginBase)
