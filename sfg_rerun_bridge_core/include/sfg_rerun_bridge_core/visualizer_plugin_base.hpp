#pragma once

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
        virtual ~VisualizerPluginBase() = default;
        VisualizerPluginBase(const VisualizerPluginBase &) = default;
        VisualizerPluginBase &operator=(const VisualizerPluginBase &) = default;
        VisualizerPluginBase(VisualizerPluginBase &&) = default;
        VisualizerPluginBase &operator=(VisualizerPluginBase &&) = default;

        virtual void clear(bool recursive = true) = 0;

    protected:
        virtual void initialize();
        const std::string &get_entity_base_path() const;
        rerun::Transform3D rerun_get_transform(std::int32_t seconds, std::uint32_t nanosecs, const std::string &frame_id, const std::string &reference_frame_id = "") const;
        void rerun_log_timestamp(std::int32_t seconds, std::uint32_t nanosecs) const;

        template <typename... Args>
        void rerun_log(Args &&...args) const;

    private:
        class PluginInitializationGuard
        {
        public:
            PluginInitializationGuard(bool &flag);
            ~PluginInitializationGuard();

        private:
            bool &m_flag;
        };

        void initialize_internal(
            const std::string &plugin_name,
            const std::string &identifier,
            VisualizerPluginContext context,
            const std::unordered_map<std::string, rclcpp::ParameterValue> &initial_parameters = {});
        virtual void initialize_internal();
        virtual void cleanup();
        void parameter_changed_callback(const rclcpp::Parameter &parameter);
        void parameter_event_callback(const rcl_interfaces::msg::ParameterEvent &event);
        std::string get_parameter_name(const std::string &name) const;

        template <typename DefaultValueType>
        rclcpp::Parameter declare_parameter(
            const std::string &name,
            const DefaultValueType &default_value,
            rcl_interfaces::msg::ParameterDescriptor descriptor = {},
            std::function<void(const rclcpp::Parameter &)> value_changed_callback = nullptr);
        void undeclare_parameter(const std::string &name);
        rclcpp::Parameter get_parameter(const std::string &name) const;

        // ROS parameters
        std::string m_plugin_name;
        std::string m_identifier;
        std::string m_entity_base_path;

        VisualizerPluginContext m_context;
        rclcpp::ParameterEventCallbackHandle::SharedPtr m_parameter_event_callback_handle;
        std::unordered_map<std::string, rclcpp::ParameterValue> m_initial_parameters;
        std::unordered_map<std::string, std::function<void(const rclcpp::Parameter &)>> m_declared_parameters;
        std::mutex m_declared_parameters_mutex;
        bool m_initializing;
    };
}

#include "sfg_rerun_bridge_core/visualizer_plugin_base.tpp"