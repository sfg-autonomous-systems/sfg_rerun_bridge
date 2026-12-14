#include "sfg_rerun_bridge/rerun_bridge.hpp"

#include <regex>
#include <stdexcept>
#include <string>
#include <vector>

#include "sfg_rerun_bridge_msgs/msg/visualizer_info.hpp"
#include "sfg_utils/cpp_utils.hpp"
#include "sfg_utils/fqn/ros_fqn_builder.hpp"

namespace sfg_rerun_bridge
{
    RerunBridge::RerunBridge(const rclcpp::NodeOptions &options)
        : Node("rerun_bridge", options),
          m_recording_stream("rerun_bridge"),
          m_parameter_event_handler(this),
          m_visualizer_manager(this, &m_recording_stream, &m_parameter_event_handler)
    {
        // Declare and retrieve ROS parameters.
        auto viewer = declare_parameter(
            "viewer",
            true,
            rcl_interfaces::msg::ParameterDescriptor()
                .set__description("Whether to spawn a Rerun viewer automatically."));

        auto port = declare_parameter(
            "port",
            0,
            rcl_interfaces::msg::ParameterDescriptor()
                .set__description("The listening port used by the Rerun viewer."));

        auto connect = declare_parameter<std::string>(
            "connect",
            "",
            rcl_interfaces::msg::ParameterDescriptor()
                .set__description("gRPC URL of a running Rerun viewer to stream to, e.g. 'rerun+http://127.0.0.1:9876/proxy'. Disabled if empty."));

        auto save = declare_parameter<std::string>(
            "save",
            "",
            rcl_interfaces::msg::ParameterDescriptor()
                .set__description("Path of an .rrd file to stream to. Disabled if empty."));

        // The sinks only hold string views, so the strings they refer to must outlive set_sinks().
        std::string viewer_url;
        std::vector<rerun::LogSink> sinks;

        if (viewer)
        {
            rerun::SpawnOptions spawn_options;
            spawn_options.port = port > 0 ? port : spawn_options.port;
            rerun::spawn(spawn_options).throw_on_failure();
            viewer_url = "rerun+http://127.0.0.1:" + std::to_string(spawn_options.port) + "/proxy";
            sinks.push_back(rerun::GrpcSink{viewer_url});
        }

        if (!connect.empty())
        {
            sinks.push_back(rerun::GrpcSink{connect});
        }

        if (!save.empty())
        {
            sinks.push_back(rerun::FileSink{save});
        }

        switch (sinks.size())
        {
            case 0:
                // Without a sink the recording stream buffers indefinitely, so at least one is required.
                throw std::runtime_error("No Rerun sink configured. Enable 'viewer' or set 'connect' and/or 'save'.");
            case 1:
                m_recording_stream.set_sinks(sinks[0]).throw_on_failure();
                break;
            case 2:
                m_recording_stream.set_sinks(sinks[0], sinks[1]).throw_on_failure();
                break;
            default:
                m_recording_stream.set_sinks(sinks[0], sinks[1], sinks[2]).throw_on_failure();
                break;
        }

        auto gui = declare_parameter(
            "gui",
            true,
            rcl_interfaces::msg::ParameterDescriptor()
                .set__description("Whether to start the Rerun bridge GUI."));

        if (gui)
        {
            m_visualizer_manager_gui = std::make_unique<sfg_imgui_vendor::MainWindow>(
                get_name(),
                [this]()
                {
                    return std::make_unique<sfg_rerun_bridge_gui::VisualizerManagerGui>(this, &m_parameter_event_handler, &m_visualizer_manager);
                },
                sfg_imgui_vendor::MainWindow::Flags::Resizable);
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
        std::string &out_identifier,
        const std::string &plugin_name,
        const std::string &identifier,
        const std::vector<rcl_interfaces::msg::Parameter> &initial_parameters)
    {
        std::unordered_map<std::string, rclcpp::ParameterValue> parsed_parameters;

        for (const auto &parameter : initial_parameters)
        {
            parsed_parameters[parameter.name] = rclcpp::ParameterValue(parameter.value);
        }

        try
        {
            out_identifier = m_visualizer_manager.add(plugin_name, identifier, parsed_parameters);
            RCLCPP_INFO(this->get_logger(), "Added visualizer '%s' using plugin '%s'.", out_identifier.c_str(), plugin_name.c_str());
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
        try
        {
            m_visualizer_manager.remove(identifier);
            RCLCPP_INFO(this->get_logger(), "Removed visualizer '%s'.", identifier.c_str());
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
        RCLCPP_INFO(this->get_logger(), "Received request to add visualizer.");
        std::string error;

        if (!(response->success = add_visualizer(
                  error,
                  response->identifier,
                  request->plugin_name,
                  request->identifier,
                  request->initial_parameters)))
        {
            response->message = error;
        }
    }

    void RerunBridge::remove_visualizer_callback(
        const std::shared_ptr<sfg_rerun_bridge_msgs::srv::RemoveVisualizer::Request> request,
        std::shared_ptr<sfg_rerun_bridge_msgs::srv::RemoveVisualizer::Response> response)
    {
        RCLCPP_INFO(this->get_logger(), "Received request to remove visualizer.");
        std::string error;

        if (!(response->success = remove_visualizer(error, request->identifier)))
        {
            response->message = error;
        }
    }

    void RerunBridge::get_active_visualizers_callback(
        const std::shared_ptr<sfg_rerun_bridge_msgs::srv::GetActiveVisualizers::Request>,
        std::shared_ptr<sfg_rerun_bridge_msgs::srv::GetActiveVisualizers::Response> response)
    {
        RCLCPP_INFO(this->get_logger(), "Received request to get active visualizers.");
        response->identifiers = m_visualizer_manager.get_active();
        response->success = true;
    }

    void RerunBridge::get_available_visualizers_callback(
        const std::shared_ptr<sfg_rerun_bridge_msgs::srv::GetAvailableVisualizers::Request>,
        std::shared_ptr<sfg_rerun_bridge_msgs::srv::GetAvailableVisualizers::Response> response)
    {
        RCLCPP_INFO(this->get_logger(), "Received request to get available visualizers.");

        for (const auto &available : m_visualizer_manager.get_available())
        {
            sfg_rerun_bridge_msgs::msg::VisualizerInfo msg;
            msg.plugin_name = available.plugin_name;
            msg.plugin_description = available.plugin_description;
            response->visualizers.push_back(msg);
        }
        response->success = true;
    }
}
