#pragma once

#include <rclcpp/rclcpp.hpp>
#include <rerun.hpp>

#include "sfg_rerun_bridge_core/visualizer_plugin_template.hpp"

namespace sfg_rerun_bridge_core
{
    template <typename Derived>
    class PeriodicVisualizerPlugin : public VisualizerPluginTemplate<Derived>
    {
    protected:
        virtual void callback() = 0;

    private:
        void initialize(
            const std::string &plugin_name,
            const std::string &identifier,
            rerun::RecordingStream *recording_stream,
            rclcpp::Node *node,
            rclcpp::ParameterEventHandler *parameter_event_handler,
            tf2_ros::Buffer *tf_buffer,
            const std::unordered_map<std::string, rclcpp::ParameterValue> &initial_parameters) override;
        void declare_parameters() override;
        void parameter_changed_callback(const rclcpp::Parameter &parameter) override;
        void initialize_timer();

        template <typename... Args>
        void invoke_callback(Args &&...args);

        rclcpp::TimerBase::SharedPtr m_timer;
    };
}

#include "sfg_rerun_bridge_core/periodic_visualizer_plugin.tpp"