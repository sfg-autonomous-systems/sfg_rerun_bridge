#include "sfg_rerun_bridge/rerun_bridge.hpp"

#include <rcl_yaml_param_parser/parser.h>

#include "sfg_rerun_bridge_core/rerun_visualizer_factory.hpp"
#include "sfg_rerun_bridge_msgs/msg/visualizer_info.hpp"
#include "sfg_utils/fqn/ros_fqn_builder.hpp"

namespace sfg_rerun_bridge
{
    RerunBridge::RerunBridge(const rclcpp::NodeOptions &options) : Node("rerun_bridge", options),
                                                                   RerunBridgeBase(get_name()),
                                                                   m_recording_stream("rerun_bridge"),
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
            start_gui();
        }

        using namespace sfg_utils::fqn;

        auto builder = RosFqnBuilder().component(Component::Custom, get_name());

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

    void RerunBridge::update_gui()
    {
    }

    void RerunBridge::gui_closed_callback()
    {
        // ToDo: We cannot use rclcpp::shutdown() here because this would shut down the whole process.
        // If we are running inside a composable node container, this would also shut down all other nodes.
        // Perhaps we can make a service call to unload this component from the container?
    }

    void RerunBridge::add_visualizer_callback(
        const std::shared_ptr<sfg_rerun_bridge_msgs::srv::AddVisualizer::Request> request,
        std::shared_ptr<sfg_rerun_bridge_msgs::srv::AddVisualizer::Response> response)
    {
        RCLCPP_INFO(this->get_logger(), "Request to add visualizer with plugin '%s' and identifier '%s'", request->visualizer.c_str(), request->identifier.c_str());

        try
        {
            if (m_rerun_visualizers.find(request->identifier) != m_rerun_visualizers.end())
            {
                throw std::runtime_error("A visualizer with identifier '" + request->identifier + "' already exists.");
            }

            m_rerun_visualizers[request->identifier] = sfg_rerun_bridge_core::RerunVisualizerFactory::create(
                request->visualizer,
                &m_recording_stream,
                this,
                &m_parameter_event_handler,
                &m_tf_buffer,
                request->identifier,
                parse_parameters(request->initial_parameters));
        }
        catch (const std::exception &e)
        {
            RCLCPP_ERROR(this->get_logger(), "Failed to add visualizer: %s", e.what());

            response->success = false;
            response->message = "Failed to add visualizer: ";
            response->message += e.what();
        }
        response->success = true;
    }

    void RerunBridge::get_active_visualizers_callback(
        [[maybe_unused]] const std::shared_ptr<sfg_rerun_bridge_msgs::srv::GetActiveVisualizers::Request> request,
        std::shared_ptr<sfg_rerun_bridge_msgs::srv::GetActiveVisualizers::Response> response)
    {
        RCLCPP_INFO(this->get_logger(), "Request to get active visualizers");

        for (const auto &[identifier, _] : m_rerun_visualizers)
        {
            response->identifiers.push_back(identifier);
        }
        response->success = true;
    }

    void RerunBridge::get_available_visualizers_callback(
        [[maybe_unused]] const std::shared_ptr<sfg_rerun_bridge_msgs::srv::GetAvailableVisualizers::Request> request,
        std::shared_ptr<sfg_rerun_bridge_msgs::srv::GetAvailableVisualizers::Response> response)
    {
        RCLCPP_INFO(this->get_logger(), "Request to get available visualizers");

        for (const auto &visualizer : sfg_rerun_bridge_core::RerunVisualizerFactory::get_available())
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
        RCLCPP_INFO(this->get_logger(), "Request to remove visualizer with identifier '%s'", request->identifier.c_str());

        if (m_rerun_visualizers.erase(request->identifier) > 0)
        {
            response->success = true;
        }
        else
        {
            response->success = false;
            response->message = "No visualizer with identifier '" + request->identifier + "' found.";
        }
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
}