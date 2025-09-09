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
        virtual ~MessageVisualizerPluginBase() = default;
        virtual void clear(bool recursive = true) = 0;

    protected:
        virtual void initialize(
            rerun::RecordingStream *recording_stream,
            rclcpp::Node *node,
            rclcpp::ParameterEventHandler *parameter_event_handler,
            tf2_ros::Buffer *tf_buffer,
            const std::string &identifier);

        virtual void cleanup();

        const std::string &get_identifier() const;
        const std::string &get_entity_path() const;
        std::int32_t get_sync_policy_queue_size() const;

        virtual void parameter_changed_callback(const rclcpp::Parameter &parameter);
        virtual void declare_parameters();
        virtual void undeclare_parameters();

        void log_timestamp(std::int32_t seconds, std::uint32_t nanosecs);
        void log_transform(std::int32_t seconds, std::uint32_t nanosecs, const std::string &frame_id, const std::string &reference_frame = "");

        rerun::RecordingStream *m_recording_stream;
        rclcpp::Node *m_node;

    private:
        void parameter_event_callback(const rcl_interfaces::msg::ParameterEvent &event);

        static size_t s_instance_count;
        static std::mutex s_mutex;
        static std::string s_tf_reference_frame;
        static double s_tf_lookup_timeout;
        static std::int32_t s_sync_policy_queue_size;

        std::string m_identifier;
        std::string m_entity_path;

        rclcpp::ParameterEventHandler *m_parameter_event_handler;
        rclcpp::ParameterEventCallbackHandle::SharedPtr m_parameter_event_callback_handle;
        tf2_ros::Buffer *m_tf_buffer;
    };
}