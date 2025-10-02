#include "sfg_rerun_bridge_core_plugins/robot_description_visualizer.hpp"

#include <ament_index_cpp/get_package_share_directory.hpp>
#include <assimp/postprocess.h>
#include <assimp/scene.h>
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
        visualize_robot_description(entity_root_path, root);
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

        if (!tf_buffer._frameExists(reference_frame_id) || !tf_buffer._frameExists(frame_id) || !tf_buffer.canTransform(reference_frame_id, frame_id, tf2::TimePointZero))
        {
            throw std::runtime_error("No transform from reference frame '" + reference_frame_id + "' to robot description root frame '" + frame_id + "'.");
        }

        std::string entity_path = "";
        std::string current_frame_id = frame_id;

        while (current_frame_id != reference_frame_id)
        {
            entity_path = current_frame_id + (entity_path.empty() ? "" : "/" + entity_path);

            if (!tf_buffer._getParent(current_frame_id, tf2::TimePointZero, current_frame_id))
            {
                throw std::runtime_error("The robot description root frame '" + m_frame_id_prefix.get() + root + "' is not a child of the reference frame '" + reference_frame_id + "'.");
            }
        }
        return get_entity_base_path() + "/" + reference_frame_id + (entity_path.empty() ? "" : "/" + entity_path);
    }

    void RobotDescriptionVisualizer::visualize_robot_description(const std::string &entity_path, const urdf::LinkConstSharedPtr &link)
    {
        if (link->visual)
        {
            visualize_link_visual(entity_path + "/_visuals", link->visual);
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
            std::string mesh_filepath = mesh->filename;

            if (mesh_filepath.empty())
            {
                break;
            }

            if (mesh_filepath.rfind("package://", 0) == 0)
            {
                std::regex mesh_filename_regex(R"(package://([^/]+)/(.*))");
                std::smatch match;

                if (std::regex_search(mesh_filepath, match, mesh_filename_regex) && match.size() != 3)
                {
                    throw std::runtime_error("Could not parse mesh filename '" + mesh_filepath + "'.");
                }
                auto package_name = match[1].str();
                auto package_relative_path = match[2].str();
                auto package_share_directory = ament_index_cpp::get_package_share_directory(package_name);
                mesh_filepath = package_share_directory + "/" + package_relative_path;
            }

            const aiScene *ai_scene = m_importer.ReadFile(mesh_filepath, aiProcess_Triangulate);

            if (!ai_scene)
            {
                throw std::runtime_error("Could not load mesh from file '" + mesh_filepath + "': " + m_importer.GetErrorString());
            }

            rerun_log(entity_path,
                      rerun::archetypes::Transform3D()
                          .with_translation({position.x(), position.y(), position.z()})
                          .with_rotation(rerun::Rotation3D(rotation)));

            for (std::uint32_t mesh_index = 0; mesh_index < ai_scene->mNumMeshes; mesh_index++)
            {
                const aiMesh *ai_mesh = ai_scene->mMeshes[mesh_index];
                const auto num_vertices = ai_mesh->mNumVertices;
                const auto num_faces = ai_mesh->mNumFaces;

                // Populate vertex attributes.
                std::vector<rerun::components::Position3D> positions(num_vertices);
                static_assert(sizeof(rerun::components::Position3D) == sizeof(aiVector3D));
                std::memcpy(positions.data(), ai_mesh->mVertices, num_vertices * sizeof(aiVector3D));

                std::vector<rerun::components::Vector3D> normals;
                static_assert(sizeof(rerun::components::Vector3D) == sizeof(aiVector3D));

                if (ai_mesh->HasNormals())
                {
                    normals.resize(num_vertices);
                    std::memcpy(normals.data(), ai_mesh->mNormals, num_vertices * sizeof(aiVector3D));
                }

                std::vector<rerun::components::Color> colors;

                if (ai_mesh->HasVertexColors(0))
                {
                    colors.resize(ai_mesh->mNumVertices);

                    for (std::uint32_t vertex = 0; vertex < ai_mesh->mNumVertices; vertex++)
                    {
                        colors[vertex] = rerun::components::Color(
                            static_cast<std::uint8_t>(ai_mesh->mColors[0][vertex].r * 255),
                            static_cast<std::uint8_t>(ai_mesh->mColors[0][vertex].g * 255),
                            static_cast<std::uint8_t>(ai_mesh->mColors[0][vertex].b * 255),
                            static_cast<std::uint8_t>(ai_mesh->mColors[0][vertex].a * 255));
                    }
                }

                std::vector<rerun::components::Texcoord2D> texcoords;

                if (ai_mesh->HasTextureCoords(0))
                {
                    texcoords.reserve(num_vertices);

                    for (std::uint32_t vertex = 0; vertex < ai_mesh->mNumVertices; vertex++)
                    {
                        texcoords.push_back(rerun::components::Texcoord2D(
                            ai_mesh->mTextureCoords[0][vertex].x,
                            ai_mesh->mTextureCoords[0][vertex].y));
                    }
                }

                // Populate triangles.
                std::vector<rerun::components::TriangleIndices> triangle_indices;
                triangle_indices.reserve(num_faces);

                for (std::uint32_t face = 0; face < num_faces; face++)
                {
                    triangle_indices.push_back(rerun::components::TriangleIndices(
                        ai_mesh->mFaces[face].mIndices[0],
                        ai_mesh->mFaces[face].mIndices[1],
                        ai_mesh->mFaces[face].mIndices[2]));
                }

                rerun_log(entity_path + "/mesh_" + std::to_string(mesh_index),
                          rerun::archetypes::Mesh3D()
                              .with_vertex_positions(positions)
                              .with_vertex_normals(normals)
                              .with_vertex_colors(colors)
                              .with_vertex_texcoords(texcoords)
                              .with_triangle_indices(triangle_indices));
            }
        }
        break;
        }
    }
}

#include <pluginlib/class_list_macros.hpp>

PLUGINLIB_EXPORT_CLASS(sfg_rerun_bridge_core_plugins::RobotDescriptionVisualizer, sfg_rerun_bridge_core::VisualizerPluginBase)