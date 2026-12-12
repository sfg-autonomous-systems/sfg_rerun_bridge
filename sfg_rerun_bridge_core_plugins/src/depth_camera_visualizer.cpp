#include "sfg_rerun_bridge_core_plugins/depth_camera_visualizer.hpp"

#include <cv_bridge/cv_bridge.hpp>
#include <eigen3/Eigen/Core>

#include "sfg_rerun_bridge_core_plugins/image_utils.hpp"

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

        m_image_plane_distance.initialize(
            *this,
            "image_plane_distance",
            0.25,
            rcl_interfaces::msg::ParameterDescriptor()
                .set__description("The distance in world units from the camera origin to the image plane when the image is shown in a 3D view. This is only used for visualization.")
                .set__floating_point_range({rcl_interfaces::msg::FloatingPointRange().set__from_value(0.0).set__to_value(10.0)}));
    }

    void DepthCameraVisualizer::callback(const sensor_msgs::msg::CameraInfo::ConstSharedPtr &camera_info_msg, const sensor_msgs::msg::Image::ConstSharedPtr &image_msg)
    {
        if (sensor_msgs::image_encodings::numChannels(image_msg->encoding) != 1)
        {
            throw std::runtime_error("Only single channel depth images are supported.");
        }

        Eigen::Matrix3f camera_intrinsics = Eigen::Map<const Eigen::Matrix<double, 3, 3, Eigen::RowMajor>>(camera_info_msg->k.data()).cast<float>();

        // Rerun supports 16-bit integer and 32-bit float depth images natively, so we pass the message's buffer through
        // without copying. This also keeps 16-bit images at half the size of the float conversion. 'depth_scale' applies
        // to the raw values in both cases, exactly as before. Other encodings are converted to float first.
        std::optional<rerun::encodings::ChannelDatatype> datatype;
        std::size_t bytes_per_pixel = 0;

        if (image_msg->encoding == sensor_msgs::image_encodings::TYPE_16UC1 || image_msg->encoding == sensor_msgs::image_encodings::MONO16)
        {
            datatype = rerun::encodings::ChannelDatatype::U16;
            bytes_per_pixel = 2;
        }
        else if (image_msg->encoding == sensor_msgs::image_encodings::TYPE_32FC1)
        {
            datatype = rerun::encodings::ChannelDatatype::F32;
            bytes_per_pixel = 4;
        }

        rerun::DepthImage image;

        if (datatype && image_utils::has_native_byte_order(*image_msg, bytes_per_pixel))
        {
            image = rerun::DepthImage(
                image_utils::get_packed_pixels(*image_msg, bytes_per_pixel),
                rerun::WidthHeight(image_msg->width, image_msg->height),
                *datatype);
        }
        else
        {
            // Rerun copies the pixels when the image is constructed, so the converted image only has to live until then.
            const auto converted_image = cv_bridge::toCvCopy(image_msg, sensor_msgs::image_encodings::TYPE_32FC1);
            image = rerun::DepthImage(
                rerun::Collection<float>::borrow(reinterpret_cast<const float *>(converted_image->image.data), converted_image->image.total() * converted_image->image.channels()),
                rerun::WidthHeight(static_cast<std::uint32_t>(converted_image->image.cols), static_cast<std::uint32_t>(converted_image->image.rows)));
        }

        set_time(camera_info_msg->header.stamp.sec, camera_info_msg->header.stamp.nanosec);
        log("",
            rerun::Pinhole(rerun::encodings::Mat3x3(camera_intrinsics.data()))
                .with_resolution(static_cast<std::int32_t>(camera_info_msg->width), static_cast<std::int32_t>(camera_info_msg->height))
                .with_parent_frame(camera_info_msg->header.frame_id)
                .with_image_plane_distance(static_cast<float>(m_image_plane_distance.get())),
            std::move(image).with_meter(static_cast<float>(m_depth_scale.get())));
    }
}

#include <pluginlib/class_list_macros.hpp>

PLUGINLIB_EXPORT_CLASS(sfg_rerun_bridge_core_plugins::DepthCameraVisualizer, sfg_rerun_bridge_core::VisualizerPluginBase)
