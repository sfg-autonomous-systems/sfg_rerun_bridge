#include "sfg_rerun_bridge_core_plugins/camera_visualizer.hpp"

#include <cv_bridge/cv_bridge.h>
#include <eigen3/Eigen/Core>

namespace sfg_rerun_bridge_core_plugins
{

    message_filters::sync_policies::ExactTime<sensor_msgs::msg::CameraInfo, sensor_msgs::msg::Image> CameraVisualizer::create_sync_policy(std::uint32_t queue_size)
    {
        return message_filters::sync_policies::ExactTime<sensor_msgs::msg::CameraInfo, sensor_msgs::msg::Image>(queue_size);
    }

    // Implementation based on https://github.com/rerun-io/cpp-example-ros2-bridge/blob/main/rerun_bridge/src/rerun_bridge/rerun_ros_interface.cpp.
    void CameraVisualizer::callback(const sensor_msgs::msg::CameraInfo::ConstSharedPtr &camera_info_msg, const sensor_msgs::msg::Image::ConstSharedPtr &image_msg)
    {
        Eigen::Matrix3f camera_intrinsics = Eigen::Map<const Eigen::Matrix<double, 3, 3, Eigen::RowMajor>>(camera_info_msg->k.data()).cast<float>();

        log_timestamp(camera_info_msg->header.stamp.sec, camera_info_msg->header.stamp.nanosec);
        log(
            get_entity_base_path(),
            get_transform(camera_info_msg->header.stamp.sec, camera_info_msg->header.stamp.nanosec, camera_info_msg->header.frame_id),
            rerun::Pinhole(rerun::datatypes::Mat3x3(camera_intrinsics.data()))
                .with_resolution(static_cast<std::int32_t>(camera_info_msg->width), static_cast<std::int32_t>(camera_info_msg->height)));

        // Single channel images are treated as depth images.
        if (sensor_msgs::image_encodings::numChannels(image_msg->encoding) == 1)
        {
            auto image = cv_bridge::toCvCopy(image_msg)->image;

            // A bit depth of 16 is interpreted as an unsigned integers in millimeters.
            if (sensor_msgs::image_encodings::bitDepth(image_msg->encoding) == 16)
            {
                log(get_entity_base_path(),
                    rerun::DepthImage(
                        rerun::Collection<std::uint16_t>::borrow(reinterpret_cast<std::uint16_t *>(image.data), image.total() * image.channels()),
                        rerun::WidthHeight(static_cast<std::uint32_t>(image.cols), static_cast<std::uint32_t>(image.rows)))
                        .with_meter(1000.0f));
            }
            // A bit depth of 32 or greater is interpreted as a float in meters.
            else if (sensor_msgs::image_encodings::bitDepth(image_msg->encoding) >= 32)
            {
                log(get_entity_base_path(),
                    rerun::DepthImage(
                        rerun::Collection<float>::borrow(reinterpret_cast<float *>(image.data), image.total() * image.channels()),
                        rerun::WidthHeight(static_cast<std::uint32_t>(image.cols), static_cast<std::uint32_t>(image.rows)))
                        .with_meter(1.0f));
            }
        }
        // All other image types are treated as color images.
        else
        {
            auto image = cv_bridge::toCvCopy(image_msg, "bgr8")->image;
            log(get_entity_base_path(),
                rerun::Image::from_rgb24(
                    rerun::Collection<std::uint8_t>::borrow(reinterpret_cast<std::uint8_t *>(image.data), image.total() * image.channels()),
                    rerun::WidthHeight(static_cast<std::uint32_t>(image.cols), static_cast<std::uint32_t>(image.rows))));
        }
    }

    void CameraVisualizer::clear()
    {
        log(get_entity_base_path(), rerun::Pinhole(), rerun::Image(), rerun::DepthImage());
    }
}

#include <pluginlib/class_list_macros.hpp>

PLUGINLIB_EXPORT_CLASS(sfg_rerun_bridge_core_plugins::CameraVisualizer, sfg_rerun_bridge_core::VisualizerPluginBase)