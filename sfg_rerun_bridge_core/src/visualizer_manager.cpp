#include "sfg_rerun_bridge_core/visualizer_manager.hpp"

#include "sfg_rerun_bridge_core/constants.hpp"

#define STRINGIFY(x) #x

namespace sfg_rerun_bridge_core
{
    std::unique_ptr<pluginlib::ClassLoader<VisualizerPluginBase>> VisualizerManager::s_plugin_loader = nullptr;
    std::mutex VisualizerManager::s_mutex;

    VisualizerManager::VisualizerManager(
        rclcpp::Node *node,
        rerun::RecordingStream *recording_stream,
        rclcpp::ParameterEventHandler *parameter_event_handler,
        tf2_ros::Buffer *tf_buffer)
        : m_context{recording_stream, node, parameter_event_handler, tf_buffer, nullptr}
    {
        if (!s_plugin_loader)
        {
            std::lock_guard lock(s_mutex);
            s_plugin_loader = std::make_unique<pluginlib::ClassLoader<VisualizerPluginBase>>(
                STRINGIFY(sfg_rerun_bridge_core),
                STRINGIFY(sfg_rerun_bridge_core::VisualizerPluginBase));
        }

        // Declare and retrieve ROS parameters.
        m_context.m_node->declare_parameter(
            constants::tf_reference_frame_id_parameter_name,
            "map",
            rcl_interfaces::msg::ParameterDescriptor()
                .set__dynamic_typing(true)
                .set__description("The reference frame to use for logging. Sensor data will be transformed into this frame before being logged."));

        m_context.m_node->declare_parameter(
            constants::tf_lookup_timeout_parameter_name,
            0.1,
            rcl_interfaces::msg::ParameterDescriptor()
                .set__dynamic_typing(true)
                .set__description("The timeout duration for transform lookups.")
                .set__floating_point_range({rcl_interfaces::msg::FloatingPointRange()
                                                .set__from_value(0.0)
                                                .set__to_value(1.0)}));

        m_context.m_node->declare_parameter(
            constants::sync_policy_queue_size_parameter_name,
            10,
            rcl_interfaces::msg::ParameterDescriptor()
                .set__dynamic_typing(true)
                .set__description("The size of the sync policy queue for synchronizing messages. This is used by message visualizers that subscribe to multiple topics.")
                .set__integer_range({rcl_interfaces::msg::IntegerRange()
                                         .set__from_value(1)
                                         .set__to_value(20)}));

        m_subscription_options = rclcpp::SubscriptionOptions();
        m_subscription_options.callback_group = m_context.m_node->create_callback_group(rclcpp::CallbackGroupType::Reentrant);
        m_context.m_subscription_options = &m_subscription_options;
    }

    VisualizerManager::~VisualizerManager()
    {
        m_context.m_node->undeclare_parameter(constants::tf_reference_frame_id_parameter_name);
        m_context.m_node->undeclare_parameter(constants::tf_lookup_timeout_parameter_name);
        m_context.m_node->undeclare_parameter(constants::sync_policy_queue_size_parameter_name);
    }

    void VisualizerManager::remove(const std::string &identifier)
    {
        std::lock_guard lock(m_mutex);
        auto iterator = m_visualizers.find(identifier);

        if (iterator != m_visualizers.end())
        {
            for (auto *observer : m_observers)
            {
                observer->remove_visualizer_callback(identifier);
            }

            m_visualizers.erase(iterator);
        }
        else
        {
            throw std::runtime_error("No visualizer with identifier '" + identifier + "' found.");
        }
    }

    std::vector<std::string> VisualizerManager::get_active()
    {
        std::lock_guard lock(m_mutex);
        std::vector<std::string> identifiers;

        for (const auto &[id, visualizer] : m_visualizers)
        {
            identifiers.push_back(id);
        }
        return identifiers;
    }

    std::vector<VisualizerManager::VisualizerInfo> VisualizerManager::get_available()
    {
        std::lock_guard lock(m_mutex);
        std::vector<VisualizerInfo> available;

        for (const auto &plugin_name : s_plugin_loader->getDeclaredClasses())
        {
            auto plugin_description = s_plugin_loader->getClassDescription(plugin_name);
            available.push_back(VisualizerInfo{plugin_name, plugin_description});
        }
        return available;
    }

    void VisualizerManager::add_observer(IVisualizerManagerObserver *observer)
    {
        std::lock_guard lock(m_mutex);

        if (std::find(m_observers.begin(), m_observers.end(), observer) == m_observers.end())
        {
            m_observers.push_back(observer);
        }
    }

    void VisualizerManager::remove_observer(IVisualizerManagerObserver *observer)
    {
        std::lock_guard lock(m_mutex);
        auto iterator = std::remove(m_observers.begin(), m_observers.end(), observer);

        if (iterator != m_observers.end())
        {
            m_observers.erase(iterator, m_observers.end());
        }
    }
}

#undef STRINGIFY