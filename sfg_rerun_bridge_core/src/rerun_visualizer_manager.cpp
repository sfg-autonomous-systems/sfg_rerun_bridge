#include "sfg_rerun_bridge_core/rerun_visualizer_manager.hpp"

#include "sfg_rerun_bridge_core/rerun_bridge_core_constants.hpp"

#define STRINGIFY(x) #x

namespace sfg_rerun_bridge_core
{
    std::unique_ptr<pluginlib::ClassLoader<RerunVisualizerPluginBase>> RerunVisualizerManager::s_plugin_loader = nullptr;
    std::mutex RerunVisualizerManager::s_mutex;

    RerunVisualizerManager::RerunVisualizerManager(rclcpp::Node *node)
    {
        if (!s_plugin_loader)
        {
            std::lock_guard lock(s_mutex);
            s_plugin_loader = std::make_unique<pluginlib::ClassLoader<RerunVisualizerPluginBase>>(
                STRINGIFY(sfg_rerun_bridge_core),
                STRINGIFY(sfg_rerun_bridge_core::RerunVisualizerPluginBase));
        }

        m_node = node;

        m_node->declare_parameter(
            tf_reference_frame_id_parameter_name,
            "map",
            rcl_interfaces::msg::ParameterDescriptor()
                .set__dynamic_typing(true)
                .set__description("The reference frame to use for logging. Sensor data will be transformed into this frame before being logged."));

        m_node->declare_parameter(
            tf_lookup_timeout_parameter_name,
            0.1,
            rcl_interfaces::msg::ParameterDescriptor()
                .set__dynamic_typing(true)
                .set__description("The timeout duration for transform lookups."));

        m_node->declare_parameter(
            sync_policy_queue_size_parameter_name,
            10,
            rcl_interfaces::msg::ParameterDescriptor()
                .set__dynamic_typing(true)
                .set__description("The size of the sync policy queue for synchronizing messages. This is used by message visualizers that subscribe to multiple topics."));
    }

    RerunVisualizerManager::~RerunVisualizerManager()
    {
        m_node->undeclare_parameter(tf_reference_frame_id_parameter_name);
        m_node->undeclare_parameter(tf_lookup_timeout_parameter_name);
        m_node->undeclare_parameter(sync_policy_queue_size_parameter_name);
    }

    void RerunVisualizerManager::destroy(const std::string &identifier)
    {
        auto iterator = m_visualizers.find(identifier);

        if (iterator != m_visualizers.end())
        {
            m_visualizers.erase(iterator);
        }
        else
        {
            throw std::runtime_error("No visualizer with identifier '" + identifier + "' found.");
        }
    }

    std::vector<std::string> RerunVisualizerManager::get_active() const
    {
        std::vector<std::string> identifiers;

        for (const auto &[id, visualizer] : m_visualizers)
        {
            identifiers.push_back(id);
        }
        return identifiers;
    }

    std::vector<RerunVisualizerManager::RerunVisualizerInfo> RerunVisualizerManager::get_available()
    {
        std::vector<RerunVisualizerInfo> available;
        std::lock_guard lock(s_mutex);

        for (const auto &plugin_name : s_plugin_loader->getDeclaredClasses())
        {
            auto plugin_description = s_plugin_loader->getClassDescription(plugin_name);
            available.push_back(RerunVisualizerInfo{plugin_name, plugin_description});
        }
        return available;
    }
}

#undef STRINGIFY