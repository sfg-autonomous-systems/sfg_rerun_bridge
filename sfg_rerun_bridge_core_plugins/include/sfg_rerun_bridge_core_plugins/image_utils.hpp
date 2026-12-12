#pragma once

#include <cstdint>
#include <cstring>
#include <optional>
#include <rcpputils/endian.hpp>
#include <rerun.hpp>
#include <sensor_msgs/image_encodings.hpp>
#include <sensor_msgs/msg/image.hpp>
#include <stdexcept>
#include <string>
#include <vector>

namespace sfg_rerun_bridge_core_plugins::image_utils
{
    // How the pixels of a ROS image map onto a Rerun image, if Rerun can use them without conversion.
    struct PixelLayout
    {
    public:
        rerun::encodings::ColorModel m_color_model;
        rerun::encodings::ChannelDatatype m_datatype;
        std::size_t m_bytes_per_channel;
        std::size_t m_bytes_per_pixel;
    };

    // Returns whether multi-byte pixel values are stored in the host's byte order. Single-byte channels always are.
    inline bool has_native_byte_order(const sensor_msgs::msg::Image &msg, std::size_t bytes_per_channel)
    {
        return bytes_per_channel == 1 || static_cast<bool>(msg.is_bigendian) == (rcpputils::endian::native == rcpputils::endian::big);
    }

    // Returns the layout of a color or grayscale image that Rerun can display as-is, or 'std::nullopt'
    // if the image has to be converted first (e.g. Bayer or YUV encodings, or foreign byte order).
    inline std::optional<PixelLayout> get_color_pixel_layout(const sensor_msgs::msg::Image &msg)
    {
        std::optional<PixelLayout> layout;

        if (msg.encoding == sensor_msgs::image_encodings::RGB8)
        {
            layout = PixelLayout{rerun::encodings::ColorModel::RGB, rerun::encodings::ChannelDatatype::U8, 1, 3};
        }
        else if (msg.encoding == sensor_msgs::image_encodings::BGR8)
        {
            layout = PixelLayout{rerun::encodings::ColorModel::BGR, rerun::encodings::ChannelDatatype::U8, 1, 3};
        }
        else if (msg.encoding == sensor_msgs::image_encodings::RGBA8)
        {
            layout = PixelLayout{rerun::encodings::ColorModel::RGBA, rerun::encodings::ChannelDatatype::U8, 1, 4};
        }
        else if (msg.encoding == sensor_msgs::image_encodings::BGRA8)
        {
            layout = PixelLayout{rerun::encodings::ColorModel::BGRA, rerun::encodings::ChannelDatatype::U8, 1, 4};
        }
        else if (msg.encoding == sensor_msgs::image_encodings::MONO8 || msg.encoding == sensor_msgs::image_encodings::TYPE_8UC1)
        {
            layout = PixelLayout{rerun::encodings::ColorModel::L, rerun::encodings::ChannelDatatype::U8, 1, 1};
        }
        else if (msg.encoding == sensor_msgs::image_encodings::MONO16 || msg.encoding == sensor_msgs::image_encodings::TYPE_16UC1)
        {
            layout = PixelLayout{rerun::encodings::ColorModel::L, rerun::encodings::ChannelDatatype::U16, 2, 2};
        }

        if (layout && !has_native_byte_order(msg, layout->m_bytes_per_channel))
        {
            return std::nullopt;
        }
        return layout;
    }

    // Returns the pixel data without row padding. If the rows are not padded, this borrows the message's
    // buffer without copying, so the message must outlive the returned collection. Otherwise it copies.
    inline rerun::Collection<std::uint8_t> get_packed_pixels(const sensor_msgs::msg::Image &msg, std::size_t bytes_per_pixel)
    {
        const auto row_size = static_cast<std::size_t>(msg.width) * bytes_per_pixel;
        const auto step = static_cast<std::size_t>(msg.step);
        const auto height = static_cast<std::size_t>(msg.height);

        if (step < row_size || msg.data.size() < step * height)
        {
            throw std::runtime_error(
                "Image data is smaller than its dimensions imply (" + std::to_string(msg.width) + "x" + std::to_string(msg.height) +
                ", step " + std::to_string(msg.step) + ", " + std::to_string(msg.data.size()) + " bytes).");
        }

        if (step == row_size)
        {
            return rerun::Collection<std::uint8_t>::borrow(msg.data.data(), row_size * height);
        }

        std::vector<std::uint8_t> packed(row_size * height);
        for (std::size_t row = 0; row < height; row++)
        {
            std::memcpy(packed.data() + row * row_size, msg.data.data() + row * step, row_size);
        }
        return rerun::Collection<std::uint8_t>::take_ownership(std::move(packed));
    }
}
