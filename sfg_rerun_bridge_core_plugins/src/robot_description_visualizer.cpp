#include "sfg_rerun_bridge_core_plugins/robot_description_visualizer.hpp"

#include <rerun/archetypes/clear.hpp>

namespace sfg_rerun_bridge_core_plugins
{
    void RobotDescriptionVisualizer::initialize()
    {
        m_frame_id_prefix.initialize(
            *this,
            "frame_id_prefix",
            std::string(""),
            rcl_interfaces::msg::ParameterDescriptor());
    }

    void RobotDescriptionVisualizer::callback(const std_msgs::msg::String::ConstSharedPtr &msg)
    {
        urdf::Model model;

        if (!model.initString(msg->data))
        {
            return;
        }

        auto root = model.getRoot();
        auto entity_root_path = get_entity_root_path(root->name);

        RCLCPP_INFO(rclcpp::get_logger("RobotDescriptionVisualizer"), "Entity root path: %s", entity_root_path.c_str());

        // visualize_robot_description(entity_root_path, root);
    }

    void RobotDescriptionVisualizer::clear()
    {
        // ToDo: Implement this.
    }

    std::string RobotDescriptionVisualizer::get_entity_root_path(const std::string &root)
    {
        std::string frame_id = m_frame_id_prefix.get() + root;
        auto reference_frame_id = get_reference_frame_id();
        auto &tf_buffer = get_tf_buffer();

        if (!tf_buffer.canTransform(reference_frame_id, frame_id, tf2::TimePointZero))
        {
            throw std::runtime_error("No transform from reference frame '" + reference_frame_id + "' to robot description root frame '" + frame_id + "'.");
        }

        std::string entity_path = "";
        bool reference_frame_found = false;

        do
        {
            entity_path = frame_id + (entity_path.empty() ? "" : "/" + entity_path);
        } while (
            reference_frame_found = frame_id == reference_frame_id,
            reference_frame_found || tf_buffer._getParent(frame_id, tf2::TimePointZero, frame_id));

        if (!reference_frame_found)
        {
            throw std::runtime_error("The robot description root frame '" + m_frame_id_prefix.get() + root + "' is not a child of the reference frame '" + reference_frame_id + "'.");
        }
        return get_entity_base_path() + "/" + entity_path;
    }

    void RobotDescriptionVisualizer::visualize_robot_description(const std::string &entity_path, const urdf::LinkConstSharedPtr &link)
    {
        if (link->visual)
        {
            visualize_link_visual(entity_path, link->visual);
        }

        for (const auto &child : link->child_links)
        {
            visualize_robot_description(entity_path + "/" + child->name, child);
        }
    }

    void RobotDescriptionVisualizer::visualize_link_visual(const std::string &entity_path, const urdf::VisualConstSharedPtr &visual)
    {
        auto position = rerun::components::PoseTranslation3D(
            static_cast<float>(visual->origin.position.x),
            static_cast<float>(visual->origin.position.y),
            static_cast<float>(visual->origin.position.z));
        auto rotation = rerun::Quaternion::from_xyzw(
            static_cast<float>(visual->origin.rotation.x),
            static_cast<float>(visual->origin.rotation.y),
            static_cast<float>(visual->origin.rotation.z),
            static_cast<float>(visual->origin.rotation.w));

        auto geometry = visual->geometry;
        auto material = visual->material;
        auto color = material ? rerun::components::Color(
                                    static_cast<std::uint8_t>(material->color.r * 255),
                                    static_cast<std::uint8_t>(material->color.g * 255),
                                    static_cast<std::uint8_t>(material->color.b * 255),
                                    static_cast<std::uint8_t>(material->color.a * 255))
                              : rerun::components::Color(200, 200, 200, 255);

        switch (geometry->type)
        {
        case urdf::Geometry::BOX:
        {
            auto box = std::dynamic_pointer_cast<urdf::Box>(geometry);
            auto half_size = rerun::components::HalfSize3D(
                static_cast<float>(box->dim.x / 2.0),
                static_cast<float>(box->dim.y / 2.0),
                static_cast<float>(box->dim.z / 2.0));

            rerun_log(entity_path, rerun::archetypes::Boxes3D()
                                       .with_centers({position})
                                       .with_half_sizes({half_size})
                                       .with_quaternions({rotation})
                                       .with_colors({color}));
            break;
        }
        case urdf::Geometry::SPHERE:
        {
            auto sphere = std::dynamic_pointer_cast<urdf::Sphere>(geometry);
            auto half_size = rerun::components::HalfSize3D(
                static_cast<float>(sphere->radius),
                static_cast<float>(sphere->radius),
                static_cast<float>(sphere->radius));

            rerun_log(entity_path, rerun::archetypes::Ellipsoids3D()
                                       .with_centers({position})
                                       .with_half_sizes({half_size})
                                       .with_quaternions({rotation})
                                       .with_colors({color}));
            break;
        }
        case urdf::Geometry::CYLINDER:
        {
            auto cylinder = std::dynamic_pointer_cast<urdf::Cylinder>(geometry);
            auto radius = static_cast<float>(cylinder->radius);
            auto length = static_cast<float>(cylinder->length);

            rerun_log(entity_path, rerun::archetypes::Cylinders3D()
                                       .with_centers({position})
                                       .with_radii({radius})
                                       .with_lengths({length})
                                       .with_quaternions({rotation})
                                       .with_colors({color}));
            break;
        }
        case urdf::Geometry::MESH:
        {
            auto mesh = std::dynamic_pointer_cast<urdf::Mesh>(geometry);

            if (mesh->filename.empty())
            {
                break;
            }

            RCLCPP_INFO(rclcpp::get_logger("RobotDescriptionVisualizer"), "Visualizing mesh: %s", mesh->filename.c_str());
            break;
        }
        }
    }
}

#include <pluginlib/class_list_macros.hpp>

PLUGINLIB_EXPORT_CLASS(sfg_rerun_bridge_core_plugins::RobotDescriptionVisualizer, sfg_rerun_bridge_core::VisualizerPluginBase)