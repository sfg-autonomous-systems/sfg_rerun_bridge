#include "sfg_rerun_bridge/rerun_bridge.hpp"

#include <rcl_yaml_param_parser/parser.h>
#include <regex>

#include "sfg_rerun_bridge_core/rerun_bridge_core_constants.hpp"
#include "sfg_rerun_bridge_msgs/msg/visualizer_info.hpp"
#include "sfg_utils/cpp_utils.hpp"
#include "sfg_utils/fqn/ros_fqn_builder.hpp"

namespace sfg_rerun_bridge
{
    RerunBridge::RerunBridge(const rclcpp::NodeOptions &options) : Node("rerun_bridge", options),
                                                                   m_recording_stream("rerun_bridge"),
                                                                   m_rerun_visualizer_manager(this),
                                                                   m_gui(nullptr),
                                                                   m_parameter_event_handler(this),
                                                                   m_tf_buffer(this->get_clock()),
                                                                   m_tf_listener(m_tf_buffer)
    {
        // Declare and retrieve ROS parameters.
        auto rerun_gui = declare_parameter(
            "rerun_gui",
            false,
            rcl_interfaces::msg::ParameterDescriptor()
                .set__description("Whether to spawn a Rerun viewer automatically."));

        auto rerun_port = declare_parameter(
            "rerun_port",
            0,
            rcl_interfaces::msg::ParameterDescriptor()
                .set__description("The listening port used by the Rerun viewer."));

        if (rerun_gui)
        {
            rerun::SpawnOptions spawn_options;
            spawn_options.port = rerun_port > 0 ? rerun_port : spawn_options.port;
            m_recording_stream.spawn(spawn_options).exit_on_failure();
        }

        auto bridge_gui = declare_parameter(
            "bridge_gui",
            false,
            rcl_interfaces::msg::ParameterDescriptor()
                .set__description("Whether to start the Rerun bridge GUI."));

        if (bridge_gui)
        {
            m_gui = std::make_unique<RerunBridgeGui>(this, &m_parameter_event_handler);
        }

        using namespace sfg_utils::fqn;

        auto builder = RosFqnBuilder().component(Component::Custom, get_name());

        // Set up interfaces.
        m_add_visualizer_service = this->create_service<sfg_rerun_bridge_msgs::srv::AddVisualizer>(
            builder.resource(Resource::Custom, "add_visualizer").build(RosFqnSegment::Component, RosFqnSegment::Resource),
            std::bind(&RerunBridge::add_visualizer_callback, this, std::placeholders::_1, std::placeholders::_2));

        m_get_active_visualizers_service = this->create_service<sfg_rerun_bridge_msgs::srv::GetActiveVisualizers>(
            builder.resource(Resource::Custom, "get_active_visualizers").build(RosFqnSegment::Component, RosFqnSegment::Resource),
            std::bind(&RerunBridge::get_active_visualizers_callback, this, std::placeholders::_1, std::placeholders::_2));

        m_get_available_visualizers_service = this->create_service<sfg_rerun_bridge_msgs::srv::GetAvailableVisualizers>(
            builder.resource(Resource::Custom, "get_available_visualizers").build(RosFqnSegment::Component, RosFqnSegment::Resource),
            std::bind(&RerunBridge::get_available_visualizers_callback, this, std::placeholders::_1, std::placeholders::_2));

        m_remove_visualizer_service = this->create_service<sfg_rerun_bridge_msgs::srv::RemoveVisualizer>(
            builder.resource(Resource::Custom, "remove_visualizer").build(RosFqnSegment::Component, RosFqnSegment::Resource),
            std::bind(&RerunBridge::remove_visualizer_callback, this, std::placeholders::_1, std::placeholders::_2));
    }

    bool RerunBridge::add_visualizer(
        std::string &out_error,
        const std::string &plugin_name,
        const std::string &identifier,
        const std::vector<rcl_interfaces::msg::Parameter> &initial_parameters)
    {
        RCLCPP_INFO(this->get_logger(), "Request to add visualizer '%s' using plugin '%s'.", identifier.c_str(), plugin_name.c_str());

        std::map<std::string, rclcpp::ParameterValue> parsed_parameters;

        for (const auto &parameter : initial_parameters)
        {
            parsed_parameters[parameter.name] = rclcpp::ParameterValue(parameter.value);
        }

        try
        {
            std::lock_guard lock(m_mutex);

            m_rerun_visualizer_manager.create(
                plugin_name,
                identifier,
                &m_recording_stream,
                this,
                &m_parameter_event_handler,
                &m_tf_buffer,
                parsed_parameters);

            if (m_gui)
            {
                m_gui->add_visualizer(identifier);
            }
        }
        catch (const std::exception &exception)
        {
            RCLCPP_ERROR(this->get_logger(), "%s", exception.what());
            out_error = exception.what();
            return false;
        }
        return true;
    }

    bool RerunBridge::remove_visualizer(std::string &out_error, const std::string &identifier)
    {
        RCLCPP_INFO(this->get_logger(), "Request to remove visualizer '%s'", identifier.c_str());

        try
        {
            std::lock_guard lock(m_mutex);

            if (m_gui)
            {
                m_gui->remove_visualizer(identifier);
            }
            m_rerun_visualizer_manager.destroy(identifier);
        }
        catch (const std::exception &exception)
        {
            RCLCPP_ERROR(this->get_logger(), "%s", exception.what());
            out_error = exception.what();
            return false;
        }
        return true;
    }

    void RerunBridge::add_visualizer_callback(
        const std::shared_ptr<sfg_rerun_bridge_msgs::srv::AddVisualizer::Request> request,
        std::shared_ptr<sfg_rerun_bridge_msgs::srv::AddVisualizer::Response> response)
    {
        std::string error;

        if (!(response->success = add_visualizer(
                  error,
                  request->plugin_name,
                  request->identifier,
                  request->initial_parameters)))
        {
            response->message = error;
        }
    }

    void RerunBridge::get_active_visualizers_callback(
        [[maybe_unused]] const std::shared_ptr<sfg_rerun_bridge_msgs::srv::GetActiveVisualizers::Request> request,
        std::shared_ptr<sfg_rerun_bridge_msgs::srv::GetActiveVisualizers::Response> response)
    {
        RCLCPP_INFO(this->get_logger(), "Request to get active visualizers");
        response->identifiers = m_rerun_visualizer_manager.get_active();
        response->success = true;
    }

    void RerunBridge::get_available_visualizers_callback(
        [[maybe_unused]] const std::shared_ptr<sfg_rerun_bridge_msgs::srv::GetAvailableVisualizers::Request> request,
        std::shared_ptr<sfg_rerun_bridge_msgs::srv::GetAvailableVisualizers::Response> response)
    {
        RCLCPP_INFO(this->get_logger(), "Request to get available visualizers");

        for (const auto &available : m_rerun_visualizer_manager.get_available())
        {
            sfg_rerun_bridge_msgs::msg::VisualizerInfo msg;
            msg.plugin_name = available.plugin_name;
            msg.plugin_description = available.plugin_description;
            response->visualizers.push_back(msg);
        }
        response->success = true;
    }

    void RerunBridge::remove_visualizer_callback(
        const std::shared_ptr<sfg_rerun_bridge_msgs::srv::RemoveVisualizer::Request> request,
        std::shared_ptr<sfg_rerun_bridge_msgs::srv::RemoveVisualizer::Response> response)
    {
        std::string error;

        if (!(response->success = remove_visualizer(error, request->identifier)))
        {
            response->message = error;
        }
    }
}