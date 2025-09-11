#include "sfg_rerun_bridge_core/message_visualizer_factory.hpp"

#define STRINGIFY(x) #x

namespace sfg_rerun_bridge_core
{
    std::unique_ptr<MessageVisualizer> MessageVisualizerFactory::create(
        const std::string &plugin_name,
        rerun::RecordingStream *recording_stream,
        rclcpp::Node *node,
        rclcpp::ParameterEventHandler *parameter_event_handler,
        tf2_ros::Buffer *tf_buffer,
        const std::string &identifier,
        const std::map<std::string, rclcpp::ParameterValue> &initial_parameters)
    {
        static auto plugin_loader = std::make_unique<pluginlib::ClassLoader<MessageVisualizerPluginBase>>(
            STRINGIFY(sfg_rerun_bridge_core),
            STRINGIFY(sfg_rerun_bridge_core::MessageVisualizerPluginBase));

        auto plugin = plugin_loader->createUniqueInstance(plugin_name);

        if (!plugin)
        {
            throw std::runtime_error("Failed to create instance of plugin '" + plugin_name + "'.");
        }

        return std::unique_ptr<MessageVisualizer>(new MessageVisualizer(
            std::move(plugin),
            recording_stream,
            node,
            parameter_event_handler,
            tf_buffer,
            identifier,
            initial_parameters));
    }
}

#undef STRINGIFY