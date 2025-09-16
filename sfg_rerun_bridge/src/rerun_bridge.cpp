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
            m_gui = std::make_unique<gui::RerunBridgeGui>(this, &m_parameter_event_handler);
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

    bool RerunBridge::remove_visualizer(std::string &out_error, const std::string &identifier)
    {
        RCLCPP_INFO(this->get_logger(), "Request to remove visualizer '%s'", identifier.c_str());

        try
        {
            if (m_gui)
            {
                m_gui->remove_visualizer_gui(identifier);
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

    std::map<std::string, rclcpp::ParameterValue> RerunBridge::parse_parameters(const std::vector<std::string> &parameters) const
    {
        std::map<std::string, rclcpp::ParameterValue> parsed_parameters;

        for (const auto &parameter_str : parameters)
        {
            auto [name, value] = parse_parameter(parameter_str);
            parsed_parameters[name] = value;
        }
        return parsed_parameters;
    }

    std::tuple<std::string, rclcpp::ParameterValue> RerunBridge::parse_parameter(const std::string &parameter_str) const
    {
        constexpr auto delimiter = ":=";
        auto delimiter_pos = parameter_str.find(delimiter);

        if (delimiter_pos == std::string::npos)
        {
            throw std::runtime_error("Invalid parameter format: '" + parameter_str + "'. Expected format is '<name>:=<value>'.");
        }

        auto name = parameter_str.substr(0, delimiter_pos);
        auto value = parameter_str.substr(delimiter_pos + strlen(delimiter));

        auto allocator = rcutils_get_default_allocator();
        auto *params_st = rcl_yaml_node_struct_init(allocator);
        const char *node_name = "node";

        if (!rcl_parse_yaml_value(node_name, name.c_str(), value.c_str(), params_st))
        {
            throw std::runtime_error("Failed to parse parameter value for parameter '" + name + "'.");
        }

        auto parameter_map = rclcpp::parameter_map_from(params_st);
        auto iterator = parameter_map.find(node_name);

        if (iterator == parameter_map.end() || iterator->second.empty())
        {
            throw std::runtime_error("Failed to parse parameter '" + name + "'.");
        }

        const auto &parameter = iterator->second.front();

        return std::make_tuple(parameter.get_name(), parameter.get_parameter_value());
    }

    void RerunBridge::add_visualizer_callback(
        const std::shared_ptr<sfg_rerun_bridge_msgs::srv::AddVisualizer::Request> request,
        std::shared_ptr<sfg_rerun_bridge_msgs::srv::AddVisualizer::Response> response)
    {
        RCLCPP_INFO(this->get_logger(), "Request to add visualizer '%s' using plugin '%s'.", request->identifier.c_str(), request->visualizer.c_str());

        std::string error;

        if (!(response->success = add_visualizer(
                  error, request->visualizer,
                  request->identifier,
                  &m_recording_stream,
                  this,
                  &m_parameter_event_handler,
                  &m_tf_buffer,
                  parse_parameters(request->initial_parameters))))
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

        for (const auto &visualizer : m_rerun_visualizer_manager.get_available())
        {
            sfg_rerun_bridge_msgs::msg::VisualizerInfo msg;
            msg.name = visualizer.name;
            msg.description = visualizer.description;
            response->visualizers.push_back(msg);
        }
        response->success = true;
    }

    void RerunBridge::remove_visualizer_callback(
        const std::shared_ptr<sfg_rerun_bridge_msgs::srv::RemoveVisualizer::Request> request,
        std::shared_ptr<sfg_rerun_bridge_msgs::srv::RemoveVisualizer::Response> response)
    {
        RCLCPP_INFO(this->get_logger(), "Request to remove visualizer '%s'", request->identifier.c_str());

        std::string error;

        if (!(response->success = remove_visualizer(error, request->identifier)))
        {
            response->message = error;
        }
    }
}