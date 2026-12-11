#pragma once

#include <assimp/scene.h>
#include <optional>
#include <std_msgs/msg/string.hpp>
#include <string>
#include <urdf/model.hpp>
#include <vector>

#include "sfg_rerun_bridge_core/message_visualizer_plugin.hpp"
#include "sfg_rerun_bridge_core/visualizer_plugin_parameter.hpp"

namespace sfg_rerun_bridge_core_plugins
{
    class RobotDescriptionVisualizer final : public sfg_rerun_bridge_core::MessageVisualizerPlugin<RobotDescriptionVisualizer, std_msgs::msg::String>
    {
    public:
        static inline const std::array<TopicInfo, 1> s_topic_infos = {
            {{"robot_description", "robot_description", rclcpp::ReliabilityPolicy::Reliable, rclcpp::DurabilityPolicy::TransientLocal}}};

        void initialize() override;
        void callback(const std_msgs::msg::String::ConstSharedPtr &msg);

    private:
        // Forward declare the struct so that we do not need to include OpenCV headers in this header file.
        struct Albedo;

        static rerun::Transform3D to_transform(aiMatrix4x4 matrix);
        static std::string resolve_mesh_path(const std::string &mesh_filename);
        static std::optional<rerun::components::Color> to_color(const urdf::MaterialConstSharedPtr &material);
        static std::optional<rerun::components::Color> to_color(const aiMaterial *material);

        void log_link(const std::string &entity_path, const urdf::LinkConstSharedPtr &link);
        void log_primitive(const std::string &entity_path, const urdf::VisualConstSharedPtr &visual);
        void log_mesh(const std::string &entity_path, const urdf::VisualConstSharedPtr &visual);
        void log_glb_asset(const std::string &entity_path, const std::string &mesh_filepath, const urdf::MaterialConstSharedPtr &material);
        void log_assimp_mesh(const std::string &entity_path, const std::string &mesh_filepath, const urdf::MaterialConstSharedPtr &material);
        void log_assimp_node(
            const std::string &entity_path,
            std::uint32_t &mesh_id,
            const aiScene *scene,
            const aiNode *node,
            aiMatrix4x4 parent_transform,
            const std::vector<Albedo> &albedos);

        std::string get_visuals_entity_path(const std::string &entity_path);

        // ROS parameters
        sfg_rerun_bridge_core::VisualizerPluginParameter<std::string> m_frame_id_prefix;
        sfg_rerun_bridge_core::VisualizerPluginParameter<bool> m_override_mesh_materials;

        urdf::Model m_model;
    };
}
