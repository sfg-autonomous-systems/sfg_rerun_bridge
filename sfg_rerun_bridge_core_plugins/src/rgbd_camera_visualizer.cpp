#include "sfg_rerun_bridge_core_plugins/rgbd_camera_visualizer.hpp"

#include <cv_bridge/cv_bridge.h>
#include <eigen3/Eigen/Core>
#include <opencv2/core/eigen.hpp>

namespace sfg_rerun_bridge_core_plugins
{

    message_filters::sync_policies::ExactTime<sensor_msgs::msg::CameraInfo, sensor_msgs::msg::Image, sensor_msgs::msg::Image> RgbdCameraVisualizer::create_sync_policy(std::uint32_t queue_size)
    {
        return message_filters::sync_policies::ExactTime<sensor_msgs::msg::CameraInfo, sensor_msgs::msg::Image, sensor_msgs::msg::Image>(queue_size);
    }

    // Implementation based on https://github.com/rerun-io/cpp-example-ros2-bridge/blob/main/rerun_bridge/src/rerun_bridge/rerun_ros_interface.cpp.
    void RgbdCameraVisualizer::callback(const sensor_msgs::msg::CameraInfo::ConstSharedPtr &camera_info_msg, const sensor_msgs::msg::Image::ConstSharedPtr &color_image_msg, const sensor_msgs::msg::Image::ConstSharedPtr &depth_image_msg)
    {
        if (sensor_msgs::image_encodings::numChannels(color_image_msg->encoding) != 3 || sensor_msgs::image_encodings::numChannels(depth_image_msg->encoding) != 1)
        {
            throw std::runtime_error("Color image has a depth encoding (" + color_image_msg->encoding + "). Did you swap the color and depth topics?");
        }

        if (color_image_msg->width != depth_image_msg->width || color_image_msg->height != depth_image_msg->height)
        {
            throw std::runtime_error(
                "Color and depth image have different resolutions (" +
                std::to_string(color_image_msg->width) + "x" +
                std::to_string(color_image_msg->height) + " vs " +
                std::to_string(depth_image_msg->width) + "x" + std::to_string(depth_image_msg->height) + ").");
        }

        Eigen::Matrix3f camera_intrinsics = Eigen::Map<const Eigen::Matrix<double, 3, 3, Eigen::RowMajor>>(camera_info_msg->k.data()).cast<float>();

        log_timestamp(camera_info_msg->header.stamp.sec, camera_info_msg->header.stamp.nanosec);
        log(
            get_entity_base_path(),
            get_transform(camera_info_msg->header.stamp.sec, camera_info_msg->header.stamp.nanosec, camera_info_msg->header.frame_id),
            rerun::Pinhole(rerun::datatypes::Mat3x3(camera_intrinsics.data()))
                .with_resolution(static_cast<std::int32_t>(camera_info_msg->width), static_cast<std::int32_t>(camera_info_msg->height)));

        auto color_image = cv_bridge::toCvCopy(color_image_msg, "bgr8")->image;
        auto depth_image = cv_bridge::toCvCopy(depth_image_msg)->image;

        Eigen::MatrixXf depth_matrix;
        cv::cv2eigen(depth_image, depth_matrix);

        if (sensor_msgs::image_encodings::bitDepth(depth_image_msg->encoding) == 16)
        {
            depth_matrix *= 0.001f; // Convert from millimeters to meters.
        }

        const auto height = depth_matrix.rows();
        const auto width = depth_matrix.cols();
        const size_t count = height * width;

        Eigen::MatrixXf u_coords = Eigen::RowVectorXf::LinSpaced(width, 0, width - 1).replicate(height, 1);
        Eigen::MatrixXf v_coords = Eigen::VectorXf::LinSpaced(height, 0, height - 1).replicate(1, width);

        Eigen::MatrixXf x_coords = (u_coords.array() - camera_intrinsics(0, 2)) * depth_matrix.array() / camera_intrinsics(0, 0);
        Eigen::MatrixXf y_coords = (v_coords.array() - camera_intrinsics(1, 2)) * depth_matrix.array() / camera_intrinsics(1, 1);
        Eigen::MatrixXf z_coords = depth_matrix;

        std::vector<rerun::Position3D> positions;
        positions.reserve(count);
        std::vector<rerun::Color> colors;
        colors.reserve(count);

        for (size_t index = 0; index < count; index++)
        {
            positions.emplace_back(x_coords.data()[index], y_coords.data()[index], z_coords.data()[index]);
            colors.emplace_back(color_image.data[index * 3 + 2], color_image.data[index * 3 + 1], color_image.data[index * 3 + 0], 255);
        }
        log(get_entity_base_path(), rerun::Points3D(std::move(positions)).with_colors(std::move(colors)));
    }

    void RgbdCameraVisualizer::clear()
    {
        log(get_entity_base_path(), rerun::Pinhole(), rerun::Points3D());
    }
}

#include <pluginlib/class_list_macros.hpp>

PLUGINLIB_EXPORT_CLASS(sfg_rerun_bridge_core_plugins::RgbdCameraVisualizer, sfg_rerun_bridge_core::VisualizerPluginBase)