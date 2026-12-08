#include "sfg_rerun_bridge_core_plugins/spatial_camera_visualizer.hpp"

#include <cv_bridge/cv_bridge.hpp>
#include <eigen3/Eigen/Core>
#include <opencv2/core/eigen.hpp>

namespace sfg_rerun_bridge_core_plugins
{
    message_filters::sync_policies::ExactTime<sensor_msgs::msg::CameraInfo, sensor_msgs::msg::Image, sensor_msgs::msg::Image> SpatialCameraVisualizer::create_sync_policy(std::uint32_t queue_size)
    {
        return message_filters::sync_policies::ExactTime<sensor_msgs::msg::CameraInfo, sensor_msgs::msg::Image, sensor_msgs::msg::Image>(queue_size);
    }

    void SpatialCameraVisualizer::initialize()
    {
        m_depth_scale.initialize(
            *this,
            "depth_scale",
            1000.0,
            rcl_interfaces::msg::ParameterDescriptor()
                .set__description("This measures how many depth map units are in a world unit. For instance, if a depth map uses millimeters and the world uses meters, this value would be 1000."));
    }

    // Implementation based on https://github.com/rerun-io/cpp-example-ros2-bridge/blob/main/rerun_bridge/src/rerun_bridge/rerun_ros_interface.cpp.
    void SpatialCameraVisualizer::callback(const sensor_msgs::msg::CameraInfo::ConstSharedPtr &camera_info_msg, const sensor_msgs::msg::Image::ConstSharedPtr &intensity_image_msg, const sensor_msgs::msg::Image::ConstSharedPtr &depth_image_msg)
    {
        if (sensor_msgs::image_encodings::numChannels(depth_image_msg->encoding) != 1)
        {
            throw std::runtime_error("Only single channel depth images are supported.");
        }

        if (intensity_image_msg->width != depth_image_msg->width || intensity_image_msg->height != depth_image_msg->height)
        {
            throw std::runtime_error(
                "Color and depth image have different resolutions (" +
                std::to_string(intensity_image_msg->width) + "x" +
                std::to_string(intensity_image_msg->height) + " vs " +
                std::to_string(depth_image_msg->width) + "x" + std::to_string(depth_image_msg->height) + ").");
        }

        Eigen::Matrix3f camera_intrinsics = Eigen::Map<const Eigen::Matrix<double, 3, 3, Eigen::RowMajor>>(camera_info_msg->k.data()).cast<float>();
        auto intensity_image = cv_bridge::toCvCopy(intensity_image_msg, "bgr8")->image;
        cv::Mat depth_image = cv_bridge::toCvCopy(depth_image_msg, "32FC1")->image / static_cast<float>(m_depth_scale.get());

        const float fx = camera_intrinsics(0, 0);
        const float fy = camera_intrinsics(1, 1);
        const float cx = camera_intrinsics(0, 2);
        const float cy = camera_intrinsics(1, 2);

        std::vector<rerun::components::Position3D> positions;
        positions.reserve(camera_info_msg->width * camera_info_msg->height);
        std::vector<rerun::components::Color> colors;
        colors.reserve(camera_info_msg->width * camera_info_msg->height);

        for (size_t v = 0; v < camera_info_msg->height; v++)
        {
            for (size_t u = 0; u < camera_info_msg->width; u++)
            {
                float z = depth_image.at<float>(v, u);
                float x = (static_cast<float>(u) - cx) / fx * z;
                float y = (static_cast<float>(v) - cy) / fy * z;
                positions.emplace_back(x, y, z);

                const cv::Vec3b &color = intensity_image.at<cv::Vec3b>(v, u);
                colors.emplace_back(color[2], color[1], color[0]);
            }
        }

        log_timestamp(camera_info_msg->header.stamp.sec, camera_info_msg->header.stamp.nanosec);
        log(get_entity_base_path(),
            get_transform(camera_info_msg->header.stamp.sec, camera_info_msg->header.stamp.nanosec, camera_info_msg->header.frame_id),
            rerun::Points3D(std::move(positions)).with_colors(std::move(colors)));
        log(get_pinhole_entity_path(),
            rerun::Pinhole(rerun::encodings::Mat3x3(camera_intrinsics.data()))
                .with_resolution(static_cast<std::int32_t>(camera_info_msg->width), static_cast<std::int32_t>(camera_info_msg->height)));
    }

    void SpatialCameraVisualizer::clear()
    {
        log_timestamp();
        log(get_entity_base_path(), rerun::Clear::FLAT);
        log(get_pinhole_entity_path(), rerun::Clear::FLAT);
    }

    std::string SpatialCameraVisualizer::get_pinhole_entity_path()
    {
        return get_entity_base_path() + "/_pinhole";
    }
}

#include <pluginlib/class_list_macros.hpp>

PLUGINLIB_EXPORT_CLASS(sfg_rerun_bridge_core_plugins::SpatialCameraVisualizer, sfg_rerun_bridge_core::VisualizerPluginBase)