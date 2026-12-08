#include "sfg_rerun_bridge_core_plugins/depth_camera_visualizer.hpp"

#include <cv_bridge/cv_bridge.hpp>
#include <eigen3/Eigen/Core>

namespace sfg_rerun_bridge_core_plugins
{
    message_filters::sync_policies::ExactTime<sensor_msgs::msg::CameraInfo, sensor_msgs::msg::Image> DepthCameraVisualizer::create_sync_policy(std::uint32_t queue_size)
    {
        return message_filters::sync_policies::ExactTime<sensor_msgs::msg::CameraInfo, sensor_msgs::msg::Image>(queue_size);
    }

    void DepthCameraVisualizer::initialize()
    {
        m_depth_scale.initialize(
            *this,
            "depth_scale",
            1000.0,
            rcl_interfaces::msg::ParameterDescriptor()
                .set__description("This measures how many depth map units are in a world unit. For instance, if a depth map uses millimeters and the world uses meters, this value would be 1000."));
    }

    // Implementation based on https://github.com/rerun-io/cpp-example-ros2-bridge/blob/main/rerun_bridge/src/rerun_bridge/rerun_ros_interface.cpp.
    void DepthCameraVisualizer::callback(const sensor_msgs::msg::CameraInfo::ConstSharedPtr &camera_info_msg, const sensor_msgs::msg::Image::ConstSharedPtr &depth_image_msg)
    {
        if (sensor_msgs::image_encodings::numChannels(depth_image_msg->encoding) != 1)
        {
            throw std::runtime_error("Only single channel depth images are supported.");
        }

        Eigen::Matrix3f camera_intrinsics = Eigen::Map<const Eigen::Matrix<double, 3, 3, Eigen::RowMajor>>(camera_info_msg->k.data()).cast<float>();
        auto depth_image = cv_bridge::toCvCopy(depth_image_msg, "32FC1")->image;

        log_timestamp(camera_info_msg->header.stamp.sec, camera_info_msg->header.stamp.nanosec);
        log(get_entity_base_path(),
            get_transform(camera_info_msg->header.stamp.sec, camera_info_msg->header.stamp.nanosec, camera_info_msg->header.frame_id),
            rerun::Pinhole(rerun::encodings::Mat3x3(camera_intrinsics.data()))
                .with_resolution(static_cast<std::int32_t>(camera_info_msg->width), static_cast<std::int32_t>(camera_info_msg->height)),
            rerun::DepthImage(
                rerun::Collection<float>::borrow(reinterpret_cast<float *>(depth_image.data), depth_image.total() * depth_image.channels()),
                rerun::WidthHeight(static_cast<std::uint32_t>(depth_image.cols), static_cast<std::uint32_t>(depth_image.rows)))
                .with_meter(static_cast<float>(m_depth_scale.get())));
    }

    void DepthCameraVisualizer::clear()
    {
        log_timestamp();
        log(get_entity_base_path(), rerun::Clear::FLAT);
    }
}

#include <pluginlib/class_list_macros.hpp>

PLUGINLIB_EXPORT_CLASS(sfg_rerun_bridge_core_plugins::DepthCameraVisualizer, sfg_rerun_bridge_core::VisualizerPluginBase)