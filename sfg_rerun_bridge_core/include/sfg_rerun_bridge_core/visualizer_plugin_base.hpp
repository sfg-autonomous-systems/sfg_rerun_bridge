#pragma once

#include <chrono>
#include <cstdint>
#include <functional>
#include <memory>
#include <mutex>
#include <string>
#include <unordered_map>
#include <unordered_set>

#include "sfg_rerun_bridge_core/visualizer_plugin_context.hpp"

namespace sfg_rerun_bridge_core
{
    class Visualizer;

    template <typename>
    class VisualizerPluginParameter;

    template <typename, typename...>
    class MessageVisualizerPlugin;

    template <typename>
    class PeriodicVisualizerPlugin;

    class VisualizerPluginBase
    {
        friend class Visualizer;

        template <typename>
        friend class VisualizerPluginParameter;

        template <typename, typename...>
        friend class MessageVisualizerPlugin;

        template <typename>
        friend class PeriodicVisualizerPlugin;

    public:
        VisualizerPluginBase() = default;
        VisualizerPluginBase(const VisualizerPluginBase &) = delete;
        VisualizerPluginBase &operator=(const VisualizerPluginBase &) = delete;
        VisualizerPluginBase(VisualizerPluginBase &&) = delete;
        VisualizerPluginBase &operator=(VisualizerPluginBase &&) = delete;
        virtual ~VisualizerPluginBase() = default;

    protected:
        void clear();
        virtual void initialize();
        std::string get_entity_base_path();
        std::string get_reference_frame_id() const;
        tf2_ros::Buffer &get_tf_buffer() const;
        rerun::Transform3D get_transform(std::int32_t seconds, std::uint32_t nanosecs, const std::string &frame_id, const std::string &reference_frame_id = "") const;
        void log_timestamp(std::chrono::nanoseconds timestamp) const;
        void log_timestamp(std::int32_t seconds, std::uint32_t nanosecs) const;
        void log_timestamp() const;

        template <typename... Args>
        void log(const std::string &entity_path, Args &&...args);

        template <typename... Args>
        void log_static(const std::string &entity_path, Args &&...args);

    private:
        class PluginInitializationGuard
        {
        public:
            PluginInitializationGuard(bool &flag);
            ~PluginInitializationGuard();

        private:
            bool &m_flag;
        };

        // Shared between the plugin and every subscription/timer callback it creates. The callbacks
        // hold a shared_ptr to it, so it outlives the plugin. A callback that runs after the plugin
        // was torn down finds 'm_destroyed' set and returns without touching the plugin.
        struct CallbackGuard
        {
            std::mutex m_mutex;
            bool m_destroyed = false;
        };

        // Wraps a subscription or timer callback so that it runs under the callback guard. Args is
        // the exact signature of the callback, because rclcpp cannot deduce it from a generic lambda.
        template <typename... Args, typename FunctionType>
        auto make_guarded_callback(FunctionType &&function) const;

        void initialize_internal(
            const std::string &plugin_name,
            const std::string &identifier,
            VisualizerPluginContext context,
            const std::unordered_map<std::string, rclcpp::ParameterValue> &initial_parameters = {});
        virtual void initialize_internal() = 0;
        void cleanup();
        void parameter_changed_callback(const rclcpp::Parameter &parameter);
        void parameter_event_callback(const rcl_interfaces::msg::ParameterEvent &event);

        template <typename DefaultValueType>
        rclcpp::Parameter declare_parameter(
            const std::string &name,
            const DefaultValueType &default_value,
            rcl_interfaces::msg::ParameterDescriptor descriptor = {},
            std::function<void(const rclcpp::Parameter &)> value_changed_callback = nullptr);

        // ROS parameters
        std::string m_plugin_name;
        std::string m_identifier;
        std::string m_entity_base_path;

        VisualizerPluginContext m_context;
        rclcpp::ParameterEventCallbackHandle::SharedPtr m_parameter_event_callback_handle;
        std::unordered_map<std::string, rclcpp::ParameterValue> m_initial_parameters;
        std::unordered_map<std::string, std::function<void(const rclcpp::Parameter &)>> m_declared_parameters;
        std::mutex m_base_mutex;
        bool m_initializing;
        std::unordered_set<std::string> m_logged_entity_paths;

        // Each plugin instance has its own mutually exclusive callback group, so callbacks of one
        // instance run one at a time, while different instances still run in parallel.
        rclcpp::SubscriptionOptions m_subscription_options;
        std::shared_ptr<CallbackGuard> m_callback_guard = std::make_shared<CallbackGuard>();
    };
}

#include "sfg_rerun_bridge_core/visualizer_plugin_base.tpp"