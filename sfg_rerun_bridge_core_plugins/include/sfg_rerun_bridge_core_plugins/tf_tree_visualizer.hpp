#pragma once

#include <tf2_msgs/msg/tf_message.hpp>

#include "sfg_rerun_bridge_core/message_visualizer_plugin.hpp"
#include "sfg_rerun_bridge_core/visualizer_plugin_parameter.hpp"

namespace sfg_rerun_bridge_core_plugins
{
    class TfTreeVisualizer final : public sfg_rerun_bridge_core::MessageVisualizerPlugin<TfTreeVisualizer, tf2_msgs::msg::TFMessage, tf2_msgs::msg::TFMessage>
    {
    public:
        static inline const std::array<TopicInfo, 2> s_topic_infos = {
            {{"tf", "/tf"},
             {"tf_static", "/tf_static", rclcpp::ReliabilityPolicy::Reliable, rclcpp::DurabilityPolicy::TransientLocal}}};

        void initialize() override;

        template <size_t Index>
        void callback(const tf2_msgs::msg::TFMessage::ConstSharedPtr &msg);

    private:
        // ROS parameters
        sfg_rerun_bridge_core::VisualizerPluginParameter<double> m_axis_length;
    };
}

#include "sfg_rerun_bridge_core_plugins/tf_tree_visualizer.tpp"
