#include "sfg_rerun_bridge_core_plugins/spatial_camera_visualizer.hpp"

#include <cmath>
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

        m_image_plane_distance.initialize(
            *this,
            "image_plane_distance",
            0.25,
            rcl_interfaces::msg::ParameterDescriptor()
                .set__description("The distance in world units from the camera origin to the image plane when the image is shown in a 3D view. This is only used for visualization.")
                .set__floating_point_range({rcl_interfaces::msg::FloatingPointRange().set__from_value(0.0).set__to_value(10.0)}));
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

        // The color image is used without a conversion if it is already RGB or BGR, and converted to RGB otherwise.
        const auto is_bgr = intensity_image_msg->encoding == sensor_msgs::image_encodings::BGR8;
        const auto intensity_image = cv_bridge::toCvShare(intensity_image_msg, is_bgr ? "bgr8" : "rgb8");
        cv::Mat depth_image = cv_bridge::toCvCopy(depth_image_msg, "32FC1")->image / static_cast<float>(m_depth_scale.get());

        const float fx = camera_intrinsics(0, 0);
        const float fy = camera_intrinsics(1, 1);
        const float cx = camera_intrinsics(0, 2);
        const float cy = camera_intrinsics(1, 2);

        std::vector<rerun::components::Position3D> positions;
        positions.reserve(depth_image.total());
        std::vector<rerun::components::Color> colors;
        colors.reserve(depth_image.total());

        for (int v = 0; v < depth_image.rows; v++)
        {
            for (int u = 0; u < depth_image.cols; u++)
            {
                float z = depth_image.at<float>(v, u);

                // Pixels with a depth of zero, a negative depth, NaN or infinity carry no measurement, so we skip them.
                if (!(z > 0.0f) || std::isinf(z))
                {
                    continue;
                }

                float x = (static_cast<float>(u) - cx) / fx * z;
                float y = (static_cast<float>(v) - cy) / fy * z;
                positions.emplace_back(x, y, z);

                const cv::Vec3b &color = intensity_image->image.at<cv::Vec3b>(v, u);
                colors.emplace_back(color[is_bgr ? 2 : 0], color[1], color[is_bgr ? 0 : 2]);
            }
        }

        set_time(camera_info_msg->header.stamp.sec, camera_info_msg->header.stamp.nanosec);
        log("",
            rerun::CoordinateFrame(camera_info_msg->header.frame_id),
            rerun::Points3D(std::move(positions)).with_colors(std::move(colors)));
        log("pinhole",
            rerun::Pinhole(rerun::encodings::Mat3x3(camera_intrinsics.data()))
                .with_resolution(static_cast<std::int32_t>(camera_info_msg->width), static_cast<std::int32_t>(camera_info_msg->height))
                .with_parent_frame(camera_info_msg->header.frame_id)
                .with_image_plane_distance(static_cast<float>(m_image_plane_distance.get())));
    }
}

#include <pluginlib/class_list_macros.hpp>

PLUGINLIB_EXPORT_CLASS(sfg_rerun_bridge_core_plugins::SpatialCameraVisualizer, sfg_rerun_bridge_core::VisualizerPluginBase)
