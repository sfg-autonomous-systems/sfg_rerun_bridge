#include "sfg_rerun_bridge_core_plugins/intensity_camera_visualizer.hpp"

#include <cv_bridge/cv_bridge.hpp>
#include <eigen3/Eigen/Core>

namespace sfg_rerun_bridge_core_plugins
{

    message_filters::sync_policies::ExactTime<sensor_msgs::msg::CameraInfo, sensor_msgs::msg::Image> IntensityCameraVisualizer::create_sync_policy(std::uint32_t queue_size)
    {
        return message_filters::sync_policies::ExactTime<sensor_msgs::msg::CameraInfo, sensor_msgs::msg::Image>(queue_size);
    }

    // Implementation based on https://github.com/rerun-io/cpp-example-ros2-bridge/blob/main/rerun_bridge/src/rerun_bridge/rerun_ros_interface.cpp.
    void IntensityCameraVisualizer::callback(const sensor_msgs::msg::CameraInfo::ConstSharedPtr &camera_info_msg, const sensor_msgs::msg::Image::ConstSharedPtr &intensity_image_msg)
    {
        Eigen::Matrix3f camera_intrinsics = Eigen::Map<const Eigen::Matrix<double, 3, 3, Eigen::RowMajor>>(camera_info_msg->k.data()).cast<float>();
        auto intensity_image = cv_bridge::toCvCopy(intensity_image_msg, "bgr8")->image;

        log_timestamp(camera_info_msg->header.stamp.sec, camera_info_msg->header.stamp.nanosec);
        log(get_entity_base_path(),
            get_transform(camera_info_msg->header.stamp.sec, camera_info_msg->header.stamp.nanosec, camera_info_msg->header.frame_id),
            rerun::Pinhole(rerun::encodings::Mat3x3(camera_intrinsics.data()))
                .with_resolution(static_cast<std::int32_t>(camera_info_msg->width), static_cast<std::int32_t>(camera_info_msg->height)),
            rerun::Image::from_rgb24(
                rerun::Collection<std::uint8_t>::borrow(reinterpret_cast<std::uint8_t *>(intensity_image.data), intensity_image.total() * intensity_image.channels()),
                rerun::WidthHeight(static_cast<std::uint32_t>(intensity_image.cols), static_cast<std::uint32_t>(intensity_image.rows))));
    }

    void IntensityCameraVisualizer::clear()
    {
        log_timestamp();
        log(get_entity_base_path(), rerun::Clear::FLAT);
    }
}

#include <pluginlib/class_list_macros.hpp>

PLUGINLIB_EXPORT_CLASS(sfg_rerun_bridge_core_plugins::IntensityCameraVisualizer, sfg_rerun_bridge_core::VisualizerPluginBase)