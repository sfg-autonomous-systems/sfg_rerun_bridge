#pragma once

#include <rclcpp/rclcpp.hpp>
#include <rerun.hpp>
#include <tf2_ros/buffer.h>

namespace sfg_rerun_bridge_core
{
    class MessageVisualizer;

    class MessageVisualizerPluginBase
    {
        friend class MessageVisualizer;

    public:
        MessageVisualizerPluginBase() = default;
        virtual ~MessageVisualizerPluginBase();
        virtual void clear(bool recursive = true) = 0;

    protected:
        virtual void parameter_changed_callback(const rclcpp::Parameter &parameter);
        virtual void declare_parameters();
        virtual void undeclare_parameters();
        virtual void initialize_subscribers() = 0;

        void set_timestamp(std::int32_t seconds, std::uint32_t nanosecs);

        rerun::RecordingStream *m_recording_stream;
        rclcpp::Node *m_node;
        rclcpp::ParameterEventHandler *m_parameter_event_handler;
        rclcpp::ParameterEventCallbackHandle::SharedPtr m_parameter_event_callback_handle;
        tf2_ros::Buffer *m_tf_buffer;
        std::string m_name;

    private:
        void initialize(
            rerun::RecordingStream *recording_stream,
            rclcpp::Node *node,
            rclcpp::ParameterEventHandler *parameter_event_handler,
            tf2_ros::Buffer *tf_buffer,
            const std::string &name);

        void parameter_event_callback(const rcl_interfaces::msg::ParameterEvent &event);
    };
}