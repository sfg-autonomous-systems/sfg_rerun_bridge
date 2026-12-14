#include "sfg_rerun_bridge_core/visualizer_manager.hpp"

#include <regex>
#include <string_view>

#include "sfg_pluginlib/plugin_loader.hpp"
#include "sfg_rerun_bridge_core/constants.hpp"
#include "sfg_utils/cpp_utils.hpp"

#define STRINGIFY(x) #x

namespace sfg_rerun_bridge_core
{
    VisualizerManager::VisualizerManager(
        rclcpp::Node *node,
        rerun::RecordingStream *recording_stream,
        rclcpp::ParameterEventHandler *parameter_event_handler)
        : m_context{recording_stream, node, parameter_event_handler},
          m_plugin_loader(sfg_pluginlib::PluginLoader<VisualizerPluginBase>::get(STRINGIFY(sfg_rerun_bridge_core), STRINGIFY(sfg_rerun_bridge_core::VisualizerPluginBase)))
    {
        // Declare and retrieve ROS parameters.
        m_context.m_node->declare_parameter(
            constants::sync_policy_queue_size_parameter_name,
            10,
            rcl_interfaces::msg::ParameterDescriptor()
                .set__dynamic_typing(true)
                .set__description("The size of the sync policy queue for synchronizing messages. This is used by message visualizers that subscribe to multiple topics.")
                .set__integer_range({rcl_interfaces::msg::IntegerRange()
                                         .set__from_value(1)
                                         .set__to_value(20)}));
    }

    VisualizerManager::~VisualizerManager()
    {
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

        for (const auto &plugin_name : m_plugin_loader->getDeclaredClasses())
        {
            auto plugin_description = m_plugin_loader->getClassDescription(plugin_name);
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

    std::string VisualizerManager::generate_identifier(const std::string &plugin_name) const
    {
        // Plugin names are lookup names such as 'sfg_rerun_bridge_core_plugins::TfTreeVisualizer', of which
        // we only use the class name: 'TfTreeVisualizer' becomes 'tf_tree_visualizer'.
        auto class_name = std::string_view(plugin_name);
        const auto class_name_start_index = class_name.find_last_of(":/");

        if (class_name_start_index != std::string_view::npos)
        {
            class_name.remove_prefix(class_name_start_index + 1);
        }

        auto base_identifier = sfg_utils::cpp_utils::camel_case_to_snake_case(class_name);

        if (!std::regex_match(base_identifier, std::regex(constants::identifier_regex)))
        {
            base_identifier = constants::fallback_base_identifier;
        }

        // We pick the first identifier that no active visualizer has, such as 'tf_tree_visualizer_1',
        // 'tf_tree_visualizer_2', and so on.
        for (std::size_t suffix = 1;; suffix++)
        {
            auto candidate = base_identifier + "_" + std::to_string(suffix);

            if (m_visualizers.count(candidate) == 0)
            {
                return candidate;
            }
        }
    }
}

#undef STRINGIFY
