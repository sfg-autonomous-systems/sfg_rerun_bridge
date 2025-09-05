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
        virtual ~MessageVisualizerBase() = default;
        virtual void clear(bool recursive = true) = 0;

    protected:
        MessageVisualizerBase(
            rerun::RecordingStream &recording_stream,
            rclcpp::Node &node,
            tf2_ros::Buffer *tf_buffer,
            const std::string &ns);

        virtual void parameter_changed_callback(const rclcpp::Parameter &parameter);
        virtual void declare_parameters();
        virtual void undeclare_parameters();
        virtual void initialize_subscribers() = 0;

        void set_timestamp(std::int32_t seconds, std::uint32_t nanosecs);

        rerun::RecordingStream &m_recording_stream;
        rclcpp::Node &m_node;
        tf2_ros::Buffer *m_tf_buffer;
        std::string m_namespace;
        std::unique_ptr<rclcpp::ParameterEventHandler> m_parameter_event_handler;
    };
}