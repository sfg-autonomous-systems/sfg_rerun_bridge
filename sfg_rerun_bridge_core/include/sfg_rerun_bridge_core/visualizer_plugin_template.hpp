#pragma once

#include <rclcpp/rclcpp.hpp>
#include <rerun.hpp>

#include "sfg_rerun_bridge_core/visualizer_plugin_base.hpp"

namespace sfg_rerun_bridge_core
{
    template <typename, typename...>
    class MessageVisualizerPlugin;

    template <typename>
    class PeriodicVisualizerPlugin;

    template <typename Derived>
    class VisualizerPluginTemplate : public VisualizerPluginBase
    {
        template <typename, typename...>
        friend class MessageVisualizerPlugin;

        template <typename>
        friend class PeriodicVisualizerPlugin;

    protected:
        virtual void declare_plugin_parameters();

        template <typename ValueType, typename MemberType>
        auto declare_plugin_parameter(MemberType Derived::*member, const std::string &name, const ValueType &default_value, rcl_interfaces::msg::ParameterDescriptor descriptor = {});

    private:
        class DeclaringParametersGuard
        {
        public:
            DeclaringParametersGuard(bool &flag);
            ~DeclaringParametersGuard();

        private:
            bool &m_flag;
        };

        virtual void initialize_internal(
            const std::string &plugin_name,
            const std::string &identifier,
            rerun::RecordingStream *recording_stream,
            rclcpp::Node *node,
            rclcpp::ParameterEventHandler *parameter_event_handler,
            tf2_ros::Buffer *tf_buffer,
            const std::unordered_map<std::string, rclcpp::ParameterValue> &initial_parameters) override;

        bool m_declaring_plugin_parameters;
    };
}

#include "sfg_rerun_bridge_core/visualizer_plugin_template.tpp"