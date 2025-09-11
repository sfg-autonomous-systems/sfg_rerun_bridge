#include "sfg_rerun_bridge_core/message_visualizer_plugin_base.hpp"

namespace sfg_rerun_bridge_core
{
    size_t sfg_rerun_bridge_core::MessageVisualizerPluginBase::s_instance_count = 0;
    std::recursive_mutex sfg_rerun_bridge_core::MessageVisualizerPluginBase::s_mutex;
    std::vector<std::string> sfg_rerun_bridge_core::MessageVisualizerPluginBase::s_declared_global_parameters;
    std::string sfg_rerun_bridge_core::MessageVisualizerPluginBase::s_tf_reference_frame_id = "map";
    double sfg_rerun_bridge_core::MessageVisualizerPluginBase::s_tf_lookup_timeout = 0.1;
    std::int32_t sfg_rerun_bridge_core::MessageVisualizerPluginBase::s_sync_policy_queue_size = 10;

    std::int32_t MessageVisualizerPluginBase::get_sync_policy_queue_size()
    {
        std::lock_guard lock(s_mutex);
        return s_sync_policy_queue_size;
    }

    const std::string &MessageVisualizerPluginBase::get_entity_base_path() const
    {
        return m_entity_base_path;
    }

    rerun::Transform3D MessageVisualizerPluginBase::rerun_get_transform(std::int32_t seconds, std::uint32_t nanosecs, const std::string &frame_id, const std::string &reference_frame_id) const
    {
        std::string tf_reference_frame_id;
        double tf_lookup_timeout;

        {
            std::lock_guard lock(s_mutex);
            tf_reference_frame_id = s_tf_reference_frame_id;
            tf_lookup_timeout = s_tf_lookup_timeout;
        }

        if (reference_frame_id != "")
        {
            tf_reference_frame_id = reference_frame_id;
        }

        auto time_point = tf2::TimePoint(std::chrono::seconds(seconds) + std::chrono::nanoseconds(nanosecs));
        auto timeout = tf2::durationFromSec(tf_lookup_timeout);
        auto transform = m_tf_buffer->lookupTransform(tf_reference_frame_id, frame_id, time_point, timeout).transform;

        return rerun::Transform3D(
            rerun::components::Translation3D(
                transform.translation.x,
                transform.translation.y,
                transform.translation.z),
            rerun::Quaternion::from_wxyz(
                transform.rotation.w,
                transform.rotation.x,
                transform.rotation.y,
                transform.rotation.z));
    }

    void MessageVisualizerPluginBase::rerun_log_timestamp(std::int32_t seconds, std::uint32_t nanosecs) const
    {
        m_recording_stream->set_time_timestamp("timestamp", std::chrono::time_point<std::chrono::nanoseconds>(std::chrono::seconds(seconds) + std::chrono::nanoseconds(nanosecs)));
    }

    void MessageVisualizerPluginBase::initialize(
        rerun::RecordingStream *recording_stream,
        rclcpp::Node *node,
        rclcpp::ParameterEventHandler *parameter_event_handler,
        tf2_ros::Buffer *tf_buffer,
        const std::string &identifier,
        const std::map<std::string, rclcpp::ParameterValue> &initial_parameters = {})
    {
        m_recording_stream = recording_stream;
        m_node = node;
        m_tf_buffer = tf_buffer;
        m_identifier = identifier;
        m_parameter_event_handler = parameter_event_handler;
        m_parameter_event_callback_handle = m_parameter_event_handler->add_parameter_event_callback(std::bind(&MessageVisualizerPluginBase::parameter_event_callback, this, std::placeholders::_1));
        m_initial_parameters = initial_parameters;

        declare_parameters();
    }

    void MessageVisualizerPluginBase::cleanup()
    {
        clear(true);

        for (const auto &name : m_declared_local_parameters)
        {
            m_node->undeclare_parameter(get_parameter_name(name));
        }

        if (m_parameter_event_handler)
        {
            m_parameter_event_handler->remove_parameter_event_callback(m_parameter_event_callback_handle);
        }

        {
            std::lock_guard lock(s_mutex);

            if (--s_instance_count == 0)
            {
                for (const auto &name : s_declared_global_parameters)
                {
                    m_node->undeclare_parameter(get_parameter_name(name));
                }

                s_declared_global_parameters.clear();
            }
        }

        m_recording_stream = nullptr;
        m_node = nullptr;
        m_tf_buffer = nullptr;
        m_parameter_event_handler = nullptr;
        m_parameter_event_callback_handle = nullptr;
        m_initial_parameters.clear();
        m_declared_local_parameters.clear();
    }

    void MessageVisualizerPluginBase::declare_parameters()
    {
        m_entity_base_path = declare_parameter(
                                 s_entity_base_path_parameter_suffix,
                                 "Entity base path used for logging to Rerun.",
                                 get_identifier())
                                 .get<std::string>();

        {
            std::lock_guard lock(s_mutex);

            if (s_instance_count++ != 0)
            {
                return;
            }

            s_tf_reference_frame_id = declare_parameter(
                                          s_tf_reference_frame_id_parameter_name,
                                          "The reference frame to use for logging. Sensor data will be transformed into this frame before being logged.",
                                          s_tf_reference_frame_id)
                                          .get<std::string>();

            s_tf_lookup_timeout = declare_parameter(
                                      s_tf_lookup_timeout_parameter_name,
                                      "The timeout duration for transform lookups.",
                                      s_tf_lookup_timeout)
                                      .get<double>();

            s_sync_policy_queue_size = declare_parameter(
                                           s_sync_policy_queue_size_parameter_name,
                                           "The size of the sync policy queue for synchronizing messages. This is used by message visualizers that subscribe to multiple topics.",
                                           s_sync_policy_queue_size)
                                           .get<std::int32_t>();
        }
    }

    void MessageVisualizerPluginBase::parameter_changed_callback(const rclcpp::Parameter &parameter)
    {
        if (parameter.get_name() == get_parameter_name(s_entity_base_path_parameter_suffix))
        {
            m_entity_base_path = parameter.as_string();
        }
        else if (parameter.get_name() == get_parameter_name(s_tf_reference_frame_id_parameter_name))
        {
            std::lock_guard lock(s_mutex);
            s_tf_reference_frame_id = parameter.as_string();
        }
        else if (parameter.get_name() == get_parameter_name(s_tf_lookup_timeout_parameter_name))
        {
            std::lock_guard lock(s_mutex);
            s_tf_lookup_timeout = parameter.as_double();
        }
        else if (parameter.get_name() == get_parameter_name(s_sync_policy_queue_size_parameter_name))
        {
            std::lock_guard lock(s_mutex);
            s_sync_policy_queue_size = parameter.as_int();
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

    bool MessageVisualizerPluginBase::is_local_parameter(const std::string &name) const
    {
        return name[0] == '.';
    }

    std::string MessageVisualizerPluginBase::get_parameter_name(const std::string &name) const
    {
        return is_local_parameter(name) ? get_identifier() + name : name;
    }

    void MessageVisualizerPluginBase::undeclare_parameter(const std::string &name)
    {
        m_node->undeclare_parameter(get_parameter_name(name));
    }

    rclcpp::Parameter MessageVisualizerPluginBase::get_parameter(const std::string &name) const
    {
        return m_node->get_parameter(get_parameter_name(name));
    }

    const std::string &MessageVisualizerPluginBase::get_identifier() const
    {
        return m_identifier;
    }
}