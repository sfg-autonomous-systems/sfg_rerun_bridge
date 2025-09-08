#include "sfg_rerun_bridge_core/message_visualizer_plugin_base.hpp"

namespace sfg_rerun_bridge_core
{
    MessageVisualizerPluginBase::~MessageVisualizerPluginBase()
    {
        if (m_parameter_event_handler)
        {
            m_parameter_event_handler->remove_parameter_event_callback(m_parameter_event_callback_handle);
        }
    }

    void MessageVisualizerPluginBase::parameter_changed_callback(const rclcpp::Parameter &parameter)
    {
        (void)parameter;
    }

    void MessageVisualizerPluginBase::declare_parameters() {}

    void MessageVisualizerPluginBase::undeclare_parameters() {}

    void MessageVisualizerPluginBase::set_timestamp(std::int32_t seconds, std::uint32_t nanosecs)
    {
        m_recording_stream->set_time_timestamp("timestamp", std::chrono::time_point<std::chrono::nanoseconds>(std::chrono::seconds(seconds) + std::chrono::nanoseconds(nanosecs)));
    }

    void MessageVisualizerPluginBase::initialize(
        rerun::RecordingStream *recording_stream,
        rclcpp::Node *node,
        rclcpp::ParameterEventHandler *parameter_event_handler,
        tf2_ros::Buffer *tf_buffer,
        const std::string &name)
    {
        m_recording_stream = recording_stream;
        m_node = node;
        m_tf_buffer = tf_buffer;
        m_name = name;
        m_parameter_event_handler = parameter_event_handler;
        m_parameter_event_callback_handle = m_parameter_event_handler->add_parameter_event_callback(std::bind(&MessageVisualizerPluginBase::parameter_event_callback, this, std::placeholders::_1));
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