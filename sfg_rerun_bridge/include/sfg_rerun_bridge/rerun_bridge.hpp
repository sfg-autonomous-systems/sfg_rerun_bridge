#pragma once

#include <rclcpp/rclcpp.hpp>
#include <rerun.hpp>
#include <tf2_ros/buffer.h>
#include <tf2_ros/transform_listener.h>

#include "sfg_rerun_bridge/gui/rerun_bridge_gui.hpp"
#include "sfg_rerun_bridge_core/rerun_visualizer_manager.hpp"
#include "sfg_rerun_bridge_msgs/srv/add_visualizer.hpp"
#include "sfg_rerun_bridge_msgs/srv/get_active_visualizers.hpp"
#include "sfg_rerun_bridge_msgs/srv/get_available_visualizers.hpp"
#include "sfg_rerun_bridge_msgs/srv/remove_visualizer.hpp"

namespace sfg_rerun_bridge
{
    class RerunBridge : public rclcpp::Node
    {
    public:
        RerunBridge(const rclcpp::NodeOptions &options);

    private:
        template <typename... Args>
        bool add_visualizer(std::string &out_error, const std::string &plugin_name, const std::string &identifier, Args &&...args);
        bool remove_visualizer(std::string &out_error, const std::string &identifier);

        std::map<std::string, rclcpp::ParameterValue> parse_parameters(const std::vector<std::string> &parameters) const;
        std::tuple<std::string, rclcpp::ParameterValue> parse_parameter(const std::string &parameter) const;

        void add_visualizer_callback(
            const std::shared_ptr<sfg_rerun_bridge_msgs::srv::AddVisualizer::Request> request,
            std::shared_ptr<sfg_rerun_bridge_msgs::srv::AddVisualizer::Response> response);

        void get_active_visualizers_callback(
            const std::shared_ptr<sfg_rerun_bridge_msgs::srv::GetActiveVisualizers::Request> request,
            std::shared_ptr<sfg_rerun_bridge_msgs::srv::GetActiveVisualizers::Response> response);

        void get_available_visualizers_callback(
            const std::shared_ptr<sfg_rerun_bridge_msgs::srv::GetAvailableVisualizers::Request> request,
            std::shared_ptr<sfg_rerun_bridge_msgs::srv::GetAvailableVisualizers::Response> response);

        void remove_visualizer_callback(
            const std::shared_ptr<sfg_rerun_bridge_msgs::srv::RemoveVisualizer::Request> request,
            std::shared_ptr<sfg_rerun_bridge_msgs::srv::RemoveVisualizer::Response> response);

        rerun::RecordingStream m_recording_stream;
        sfg_rerun_bridge_core::RerunVisualizerManager m_rerun_visualizer_manager;
        std::unique_ptr<gui::RerunBridgeGui> m_gui;

        rclcpp::ParameterEventHandler m_parameter_event_handler;
        tf2_ros::Buffer m_tf_buffer;
        tf2_ros::TransformListener m_tf_listener;

        rclcpp::Service<sfg_rerun_bridge_msgs::srv::AddVisualizer>::SharedPtr m_add_visualizer_service;
        rclcpp::Service<sfg_rerun_bridge_msgs::srv::GetActiveVisualizers>::SharedPtr m_get_active_visualizers_service;
        rclcpp::Service<sfg_rerun_bridge_msgs::srv::GetAvailableVisualizers>::SharedPtr m_get_available_visualizers_service;
        rclcpp::Service<sfg_rerun_bridge_msgs::srv::RemoveVisualizer>::SharedPtr m_remove_visualizer_service;
    };
}

#include "sfg_rerun_bridge/rerun_bridge.tpp"