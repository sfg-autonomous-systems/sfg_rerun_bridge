#pragma once

#include <rclcpp/rclcpp.hpp>
#include <rerun.hpp>
#include <tf2_ros/buffer.h>

namespace sfg_rerun_bridge::message_visualizers
{
    class MessageVisualizerHandle;

    class MessageVisualizerBase
    {
        friend class MessageVisualizerHandle;

    public:
        virtual void clear(bool recursive = true) = 0;
        virtual void set_parameters(const std::vector<rclcpp::Parameter> &parameters);

    protected:
        MessageVisualizerBase(rerun::RecordingStream &recording_stream, tf2_ros::Buffer *tf_buffer, const std::vector<std::string> &topic_names);
        virtual void declare_parameters();
        virtual void undeclare_parameters();
        void set_timestamp(std::int32_t seconds, std::uint32_t nanosecs);

        rerun::RecordingStream &m_recording_stream;
        tf2_ros::Buffer *m_tf_buffer;
        std::vector<std::string> m_topic_names;
    };
}