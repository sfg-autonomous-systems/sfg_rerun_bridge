#include "sfg_rerun_bridge_core_plugins/intensity_camera_visualizer.hpp"

#include <cv_bridge/cv_bridge.hpp>
#include <eigen3/Eigen/Core>

#include "sfg_rerun_bridge_core_plugins/image_utils.hpp"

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

    void IntensityCameraVisualizer::callback(const sensor_msgs::msg::CameraInfo::ConstSharedPtr &camera_info_msg, const sensor_msgs::msg::Image::ConstSharedPtr &image_msg)
    {
        Eigen::Matrix3f camera_intrinsics = Eigen::Map<const Eigen::Matrix<double, 3, 3, Eigen::RowMajor>>(camera_info_msg->k.data()).cast<float>();

        // Rerun can display the common encodings directly, so we pass the message's buffer through without copying.
        // Only other encodings (e.g. Bayer or YUV) are converted to RGB first.
        rerun::Image image;

        if (auto layout = image_utils::get_color_pixel_layout(*image_msg))
        {
            image = rerun::Image(
                image_utils::get_packed_pixels(*image_msg, layout->m_bytes_per_pixel),
                rerun::WidthHeight(image_msg->width, image_msg->height),
                layout->m_color_model,
                layout->m_datatype);
        }
        else
        {
            // Rerun copies the pixels when the image is constructed, so the converted image only has to live until then.
            const auto converted_image = cv_bridge::toCvCopy(image_msg, sensor_msgs::image_encodings::RGB8);
            image = rerun::Image::from_rgb24(
                rerun::Collection<std::uint8_t>::borrow(converted_image->image.data, converted_image->image.total() * converted_image->image.channels()),
                rerun::WidthHeight(static_cast<std::uint32_t>(converted_image->image.cols), static_cast<std::uint32_t>(converted_image->image.rows)));
        }

        set_time(camera_info_msg->header.stamp.sec, camera_info_msg->header.stamp.nanosec);
        log("",
            rerun::Pinhole(rerun::encodings::Mat3x3(camera_intrinsics.data()))
                .with_resolution(static_cast<std::int32_t>(camera_info_msg->width), static_cast<std::int32_t>(camera_info_msg->height))
                .with_parent_frame(camera_info_msg->header.frame_id)
                .with_image_plane_distance(static_cast<float>(m_image_plane_distance.get())),
            image);
    }
}

#include <pluginlib/class_list_macros.hpp>

PLUGINLIB_EXPORT_CLASS(sfg_rerun_bridge_core_plugins::IntensityCameraVisualizer, sfg_rerun_bridge_core::VisualizerPluginBase)
