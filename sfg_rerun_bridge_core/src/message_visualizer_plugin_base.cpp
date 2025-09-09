#include "sfg_rerun_bridge_core/message_visualizer_plugin_base.hpp"

namespace sfg_rerun_bridge_core
{
    namespace
    {
        constexpr auto tf_reference_frame_parameter_name = "tf.reference_frame";
        constexpr auto tf_lookup_timeout_parameter_name = "tf.lookup_timeout";
        constexpr auto sync_policy_queue_size_parameter_name = "sync_policy.queue_size";

        constexpr auto entity_path_parameter_suffix = ".entity_path";
    }

    size_t sfg_rerun_bridge_core::MessageVisualizerPluginBase::s_instance_count = 0;
    std::mutex sfg_rerun_bridge_core::MessageVisualizerPluginBase::s_mutex;

    std::string sfg_rerun_bridge_core::MessageVisualizerPluginBase::s_tf_reference_frame = "map";
    double sfg_rerun_bridge_core::MessageVisualizerPluginBase::s_tf_lookup_timeout = 0.1;
    std::int32_t sfg_rerun_bridge_core::MessageVisualizerPluginBase::s_sync_policy_queue_size = 10;

    void MessageVisualizerPluginBase::initialize(
        rerun::RecordingStream *recording_stream,
        rclcpp::Node *node,
        rclcpp::ParameterEventHandler *parameter_event_handler,
        tf2_ros::Buffer *tf_buffer,
        const std::string &identifier)
    {
        m_recording_stream = recording_stream;
        m_node = node;
        m_tf_buffer = tf_buffer;
        m_identifier = identifier;
        m_parameter_event_handler = parameter_event_handler;
        m_parameter_event_callback_handle = m_parameter_event_handler->add_parameter_event_callback(std::bind(&MessageVisualizerPluginBase::parameter_event_callback, this, std::placeholders::_1));

        declare_parameters();
    }

    void MessageVisualizerPluginBase::cleanup()
    {
        clear(true);

        if (m_parameter_event_handler)
        {
            m_parameter_event_handler->remove_parameter_event_callback(m_parameter_event_callback_handle);
        }

        undeclare_parameters();
    }

    const std::string &MessageVisualizerPluginBase::get_identifier() const
    {
        return m_identifier;
    }

    const std::string &MessageVisualizerPluginBase::get_entity_path() const
    {
        return m_entity_path;
    }

    std::int32_t MessageVisualizerPluginBase::get_sync_policy_queue_size() const
    {
        std::lock_guard<std::mutex> lock(s_mutex);
        return s_sync_policy_queue_size;
    }

    void MessageVisualizerPluginBase::parameter_changed_callback(const rclcpp::Parameter &parameter)
    {
        if (parameter.get_name() == m_identifier + entity_path_parameter_suffix)
        {
            m_entity_path = parameter.as_string();
        }
        else if (parameter.get_name() == tf_reference_frame_parameter_name)
        {
            std::lock_guard<std::mutex> lock(s_mutex);
            s_tf_reference_frame = parameter.as_string();
        }
        else if (parameter.get_name() == tf_lookup_timeout_parameter_name)
        {
            std::lock_guard<std::mutex> lock(s_mutex);
            s_tf_lookup_timeout = parameter.as_double();
        }
        else if (parameter.get_name() == sync_policy_queue_size_parameter_name)
        {
            std::lock_guard<std::mutex> lock(s_mutex);
            s_sync_policy_queue_size = parameter.as_int();
        }
    }

    void MessageVisualizerPluginBase::declare_parameters()
    {
        m_node->declare_parameter(
            m_identifier + entity_path_parameter_suffix,
            m_identifier,
            rcl_interfaces::msg::ParameterDescriptor()
                .set__dynamic_typing(true)
                .set__description("Entity path used for logging to Rerun."));

        {
            std::lock_guard<std::mutex> lock(s_mutex);

            if (s_instance_count == 0)
            {
                s_tf_reference_frame = m_node->declare_parameter(
                    tf_reference_frame_parameter_name,
                    s_tf_reference_frame,
                    rcl_interfaces::msg::ParameterDescriptor()
                        .set__dynamic_typing(true)
                        .set__description("The reference frame to use for logging. Sensor data will be transformed into this frame before being logged."));

                s_tf_lookup_timeout = m_node->declare_parameter(
                    tf_lookup_timeout_parameter_name,
                    s_tf_lookup_timeout,
                    rcl_interfaces::msg::ParameterDescriptor()
                        .set__dynamic_typing(true)
                        .set__description("The timeout duration for transform lookups."));

                s_sync_policy_queue_size = m_node->declare_parameter(
                    sync_policy_queue_size_parameter_name,
                    s_sync_policy_queue_size,
                    rcl_interfaces::msg::ParameterDescriptor()
                        .set__dynamic_typing(true)
                        .set__description("The size of the sync policy queue for synchronizing messages. This is used by message visualizers that subscribe to multiple topics."));
            }
            s_instance_count++;
        }
    }

    void MessageVisualizerPluginBase::undeclare_parameters()
    {
        m_node->undeclare_parameter(m_identifier + entity_path_parameter_suffix);

        {
            std::lock_guard<std::mutex> lock(s_mutex);

            if (s_instance_count == 1)
            {
                m_node->undeclare_parameter(tf_reference_frame_parameter_name);
                m_node->undeclare_parameter(tf_lookup_timeout_parameter_name);
                m_node->undeclare_parameter(sync_policy_queue_size_parameter_name);
            }
            s_instance_count--;
        }
    }

    void MessageVisualizerPluginBase::log_timestamp(std::int32_t seconds, std::uint32_t nanosecs)
    {
        m_recording_stream->set_time_timestamp("timestamp", std::chrono::time_point<std::chrono::nanoseconds>(std::chrono::seconds(seconds) + std::chrono::nanoseconds(nanosecs)));
    }

    void MessageVisualizerPluginBase::log_transform(std::int32_t seconds, std::uint32_t nanosecs, const std::string &frame_id, const std::string &reference_frame)
    {
        std::string tf_reference_frame;
        double tf_lookup_timeout;

        {
            std::lock_guard<std::mutex> lock(s_mutex);
            tf_reference_frame = s_tf_reference_frame;
            tf_lookup_timeout = s_tf_lookup_timeout;
        }

        if (reference_frame != "")
        {
            tf_reference_frame = reference_frame;
        }

        try
        {
            auto time_point = tf2::TimePoint(std::chrono::seconds(seconds) + std::chrono::nanoseconds(nanosecs));
            auto timeout = tf2::durationFromSec(tf_lookup_timeout);
            auto transform = m_tf_buffer->lookupTransform(tf_reference_frame, frame_id, time_point, timeout).transform;

            m_recording_stream->log(
                m_entity_path,
                rerun::Transform3D(
                    rerun::components::Translation3D(
                        transform.translation.x,
                        transform.translation.y,
                        transform.translation.z),
                    rerun::Quaternion::from_wxyz(
                        transform.rotation.w,
                        transform.rotation.x,
                        transform.rotation.y,
                        transform.rotation.z)));
        }
        catch (const std::exception &exception)
        {
            RCLCPP_WARN(m_node->get_logger(), "Error looking up transform from '%s' to '%s': %s", tf_reference_frame.c_str(), frame_id.c_str(), exception.what());
        }
    }

    void MessageVisualizerPluginBase::parameter_event_callback(const rcl_interfaces::msg::ParameterEvent &event)
    {
        if (event.node != m_node->get_name())
        {
            return;
        }

        for (const auto &new_parameter : event.new_parameters)
        {
            parameter_changed_callback(rclcpp::Parameter::from_parameter_msg(new_parameter));
        }

        for (const auto &changed_parameter : event.changed_parameters)
        {
            parameter_changed_callback(rclcpp::Parameter::from_parameter_msg(changed_parameter));
        }
    }
}