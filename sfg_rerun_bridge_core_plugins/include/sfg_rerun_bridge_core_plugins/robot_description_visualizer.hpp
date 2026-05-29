#pragma once

#include <assimp/scene.h>
#include <std_msgs/msg/string.hpp>
#include <urdf/model.hpp>

#include "sfg_rerun_bridge_core/message_visualizer_plugin.hpp"
#include "sfg_rerun_bridge_core/visualizer_plugin_parameter.hpp"

namespace sfg_rerun_bridge_core_plugins
{
    class RobotDescriptionVisualizer final : public sfg_rerun_bridge_core::MessageVisualizerPlugin<RobotDescriptionVisualizer, std_msgs::msg::String>
    {
    public:
        static inline const std::array<TopicInfo, 1> s_topic_infos = {
            {{"robot_description", rclcpp::ReliabilityPolicy::Reliable, rclcpp::DurabilityPolicy::TransientLocal}}};

        void initialize() override;
        void callback(const std_msgs::msg::String::ConstSharedPtr &msg);
        void clear() override;

    private:
        std::string get_entity_root_path(const std::string &root);
        void log_robot_description(const std::string &entity_path, const urdf::LinkConstSharedPtr &link);
        void log_link_visual(const std::string &entity_path, const urdf::VisualConstSharedPtr &visual);
        void log_primitive(const std::string &entity_path, const urdf::VisualConstSharedPtr &visual);
        void log_mesh(const std::string &entity_path, const urdf::VisualConstSharedPtr &visual);
        void log_assimp_node(const std::string &entity_path, std::uint32_t &mesh_id, const aiScene *scene, const aiNode *node, aiMatrix4x4 parent_transform);

        void clear_robot_description(const std::string &entity_path, const urdf::LinkConstSharedPtr &link);
        std::string get_visuals_entity_path(const std::string &entity_path);
        rerun::archetypes::Transform3D to_transform(aiMatrix4x4 matrix);

        // ROS parameters
        sfg_rerun_bridge_core::VisualizerPluginParameter<std::string> m_frame_id_prefix;

        urdf::Model m_model;
    };
}