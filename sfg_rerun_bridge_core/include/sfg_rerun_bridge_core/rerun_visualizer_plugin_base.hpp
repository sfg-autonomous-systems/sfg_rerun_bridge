#pragma once

#include <rclcpp/rclcpp.hpp>
#include <rerun.hpp>
#include <tf2_ros/buffer.h>

namespace sfg_rerun_bridge_core
{
    class RerunVisualizer;

    template <typename>
    class RerunVisualizerPluginTemplate;

    template <typename, typename...>
    class MessageVisualizerPlugin;

    template <typename>
    class PeriodicVisualizerPlugin;

    class RerunVisualizerPluginBase
    {
        friend class RerunVisualizer;

        template <typename>
        friend class RerunVisualizerPluginTemplate;

        template <typename, typename...>
        friend class MessageVisualizerPlugin;

        template <typename>
        friend class PeriodicVisualizerPlugin;

    public:
        RerunVisualizerPluginBase() = default;
        virtual ~RerunVisualizerPluginBase() = default;
        RerunVisualizerPluginBase(const RerunVisualizerPluginBase &) = default;
        RerunVisualizerPluginBase &operator=(const RerunVisualizerPluginBase &) = default;
        RerunVisualizerPluginBase(RerunVisualizerPluginBase &&) = default;
        RerunVisualizerPluginBase &operator=(RerunVisualizerPluginBase &&) = default;

        virtual void clear(bool recursive = true) = 0;

    protected:
        const std::string &get_entity_base_path() const;
        rerun::Transform3D rerun_get_transform(std::int32_t seconds, std::uint32_t nanosecs, const std::string &frame_id, const std::string &reference_frame_id = "") const;
        void rerun_log_timestamp(std::int32_t seconds, std::uint32_t nanosecs) const;

        template <typename... Args>
        void rerun_log(Args &&...args) const;

    private:
        virtual void initialize(
            const std::string &name,
            const std::string &identifier,
            rerun::RecordingStream *recording_stream,
            rclcpp::Node *node,
            rclcpp::ParameterEventHandler *parameter_event_handler,
            tf2_ros::Buffer *tf_buffer,
            const std::map<std::string, rclcpp::ParameterValue> &initial_parameters = {});
        virtual void cleanup();
        virtual void declare_parameters();
        virtual void parameter_changed_callback(const rclcpp::Parameter &parameter);
        void parameter_event_callback(const rcl_interfaces::msg::ParameterEvent &event);
        bool is_local_parameter(const std::string &name) const;
        std::string get_parameter_name(const std::string &name) const;
        const std::string &get_identifier() const;

        template <typename ValueType>
        rclcpp::ParameterValue declare_parameter(const std::string &name, const std::string &description, const ValueType &default_value);
        void undeclare_parameter(const std::string &name);
        rclcpp::Parameter get_parameter(const std::string &name) const;

        // ROS parameters
        std::string m_name;
        std::string m_identifier;
        std::string m_entity_base_path;

        rerun::RecordingStream *m_recording_stream;
        rclcpp::Node *m_node;
        rclcpp::ParameterEventHandler *m_parameter_event_handler;
        rclcpp::ParameterEventCallbackHandle::SharedPtr m_parameter_event_callback_handle;
        tf2_ros::Buffer *m_tf_buffer;
        std::map<std::string, rclcpp::ParameterValue> m_initial_parameters;
        std::vector<std::string> m_declared_local_parameters;
    };
}

#include "sfg_rerun_bridge_core/rerun_visualizer_plugin_base.tpp"