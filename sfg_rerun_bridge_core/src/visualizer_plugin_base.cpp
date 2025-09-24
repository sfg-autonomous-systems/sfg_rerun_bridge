#include "sfg_rerun_bridge_core/visualizer_plugin_base.hpp"

#include <regex>

#include "sfg_rerun_bridge_core/parameter_utils.hpp"
#include "sfg_rerun_bridge_core/constants.hpp"

namespace sfg_rerun_bridge_core
{
    const std::string &VisualizerPluginBase::get_entity_base_path() const
    {
        return m_entity_base_path;
    }

    rerun::Transform3D VisualizerPluginBase::rerun_get_transform(std::int32_t seconds, std::uint32_t nanosecs, const std::string &frame_id, const std::string &reference_frame_id) const
    {
        std::string tf_reference_frame_id;
        double tf_lookup_timeout;

        {
            tf_reference_frame_id = get_parameter(constants::tf_reference_frame_id_parameter_name).as_string();
            tf_lookup_timeout = get_parameter(constants::tf_lookup_timeout_parameter_name).as_double();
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

    void VisualizerPluginBase::rerun_log_timestamp(std::int32_t seconds, std::uint32_t nanosecs) const
    {
        m_recording_stream->set_time_timestamp("timestamp", std::chrono::time_point<std::chrono::nanoseconds>(std::chrono::seconds(seconds) + std::chrono::nanoseconds(nanosecs)));
    }

    void VisualizerPluginBase::initialize_internal(
        const std::string &plugin_name,
        const std::string &identifier,
        rerun::RecordingStream *recording_stream,
        rclcpp::Node *node,
        rclcpp::ParameterEventHandler *parameter_event_handler,
        tf2_ros::Buffer *tf_buffer,
        const std::unordered_map<std::string, rclcpp::ParameterValue> &initial_parameters)
    {
        if (!std::regex_match(identifier, std::regex(constants::identifier_regex)))
        {
            throw std::invalid_argument("The identifier '" + identifier + "' is invalid. It has to match the regex '" + constants::identifier_regex + "'.");
        }

        m_plugin_name = plugin_name;
        m_identifier = identifier;
        m_recording_stream = recording_stream;
        m_node = node;
        m_tf_buffer = tf_buffer;
        m_parameter_event_handler = parameter_event_handler;
        m_parameter_event_callback_handle = m_parameter_event_handler->add_parameter_event_callback(std::bind(&VisualizerPluginBase::parameter_event_callback, this, std::placeholders::_1));
        m_initial_parameters = initial_parameters;

        declare_parameters();
    }

    void VisualizerPluginBase::cleanup()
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

        m_recording_stream = nullptr;
        m_node = nullptr;
        m_tf_buffer = nullptr;
        m_parameter_event_handler = nullptr;
        m_parameter_event_callback_handle = nullptr;
        m_initial_parameters.clear();
        m_declared_local_parameters.clear();
    }

    void VisualizerPluginBase::declare_parameters()
    {
        m_entity_base_path = declare_parameter(
                                 constants::entity_base_path_parameter_suffix,
                                 get_identifier(),
                                 rcl_interfaces::msg::ParameterDescriptor()
                                     .set__description("The entity base path used for logging to Rerun."))
                                 .get<std::string>();

        // Sadly we cannot make this parameter read-only because ROS2 Humble doesn't support undeclaring read-only parameters.
        m_plugin_name = declare_parameter(
                            constants::plugin_name_parameter_suffix,
                            m_plugin_name,
                            rcl_interfaces::msg::ParameterDescriptor()
                                .set__description("The name of the plugin. Do not change this value.")
                                .set__additional_constraints("plugin_flags:=ReadOnly"))
                            .get<std::string>();
    }

    void VisualizerPluginBase::parameter_changed_callback(const rclcpp::Parameter &parameter)
    {
        if (parameter.get_name() == get_parameter_name(constants::entity_base_path_parameter_suffix))
        {
            m_entity_base_path = parameter.as_string();
        }
    }

    void VisualizerPluginBase::parameter_event_callback(const rcl_interfaces::msg::ParameterEvent &event)
    {
        if (event.node != m_node->get_fully_qualified_name())
        {
            return;
        }

        for (const auto &parameter : event.new_parameters)
        {
            parameter_changed_callback(rclcpp::Parameter::from_parameter_msg(parameter));
        }

        for (const auto &parameter : event.changed_parameters)
        {
            parameter_changed_callback(rclcpp::Parameter::from_parameter_msg(parameter));
        }
    }

    std::string VisualizerPluginBase::get_parameter_name(const std::string &name) const
    {
        return get_visualizer_parameter_name(get_identifier(), name);
    }

    void VisualizerPluginBase::undeclare_parameter(const std::string &name)
    {
        m_node->undeclare_parameter(get_parameter_name(name));
    }

    rclcpp::Parameter VisualizerPluginBase::get_parameter(const std::string &name) const
    {
        return m_node->get_parameter(get_parameter_name(name));
    }

    const std::string &VisualizerPluginBase::get_identifier() const
    {
        return m_identifier;
    }
}