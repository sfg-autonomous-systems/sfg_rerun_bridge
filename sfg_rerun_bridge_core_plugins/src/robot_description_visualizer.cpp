#include "sfg_rerun_bridge_core_plugins/robot_description_visualizer.hpp"

#include <ament_index_cpp/get_package_share_directory.hpp>
#include <assimp/Importer.hpp>
#include <assimp/postprocess.h>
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
        if (!m_model.initString(msg->data))
        {
            return;
        }

        auto root = m_model.getRoot();
        auto entity_root_path = get_entity_root_path(root->name);
        log_timestamp();
        log_robot_description(entity_root_path, root);
    }

    void RobotDescriptionVisualizer::clear()
    {
        if (m_model.getRoot() == nullptr)
        {
            m_model.clear();
            return;
        }

        auto root = m_model.getRoot();
        auto entity_root_path = get_entity_root_path(root->name);
        log_timestamp();
        clear_robot_description(entity_root_path, root);
        m_model.clear();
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

    void RobotDescriptionVisualizer::log_robot_description(const std::string &entity_path, const urdf::LinkConstSharedPtr &link)
    {
        if (link->visual)
        {
            log_link_visual(get_visuals_entity_path(entity_path), link->visual);
        }

        for (const auto &child : link->child_links)
        {
            log_robot_description(entity_path + "/" + child->name, child);
        }
    }

    void RobotDescriptionVisualizer::log_link_visual(const std::string &entity_path, const urdf::VisualConstSharedPtr &visual)
    {
        if (visual->geometry->type == urdf::Geometry::MESH)
        {
            log_mesh(entity_path, visual);
        }
        else
        {
            log_primitive(entity_path, visual);
        }
    }

    void RobotDescriptionVisualizer::log_primitive(const std::string &entity_path, const urdf::VisualConstSharedPtr &visual)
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

            log(entity_path, rerun::archetypes::Boxes3D()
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

            log(entity_path, rerun::archetypes::Ellipsoids3D()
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

            log(entity_path, rerun::archetypes::Cylinders3D()
                                 .with_centers({position})
                                 .with_radii({radius})
                                 .with_lengths({length})
                                 .with_quaternions({rotation})
                                 .with_colors({color}));
            break;
        }
        default:
            break;
        }
    }
    void RobotDescriptionVisualizer::log_mesh(const std::string &entity_path, const urdf::VisualConstSharedPtr &visual)
    {
        auto geometry = visual->geometry;
        auto mesh = std::dynamic_pointer_cast<urdf::Mesh>(geometry);
        std::string mesh_filepath = mesh->filename;

        if (mesh_filepath.empty())
        {
            return;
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

        Assimp::Importer importer;
        const aiScene *scene = importer.ReadFile(mesh_filepath, aiProcess_Triangulate);

        if (!scene)
        {
            throw std::runtime_error("Could not load mesh from file '" + mesh_filepath + "': " + importer.GetErrorString());
        }

        auto position = rerun::components::Translation3D(
            static_cast<float>(visual->origin.position.x),
            static_cast<float>(visual->origin.position.y),
            static_cast<float>(visual->origin.position.z));
        auto rotation = rerun::Rotation3D(rerun::Quaternion::from_xyzw(
            static_cast<float>(visual->origin.rotation.x),
            static_cast<float>(visual->origin.rotation.y),
            static_cast<float>(visual->origin.rotation.z),
            static_cast<float>(visual->origin.rotation.w)));
        auto scale = rerun::components::Scale3D(
            static_cast<float>(mesh->scale.x),
            static_cast<float>(mesh->scale.y),
            static_cast<float>(mesh->scale.z));

        std::uint32_t mesh_id = 0;
        log(entity_path, rerun::archetypes::Transform3D().with_translation(position).with_rotation(rotation).with_scale(scale));
        log_assimp_node(entity_path, mesh_id, scene, scene->mRootNode, aiMatrix4x4());
    }

    void RobotDescriptionVisualizer::log_assimp_node(const std::string &entity_path, std::uint32_t &mesh_id, const aiScene *scene, const aiNode *node, aiMatrix4x4 parent_transform)
    {
        auto transform = parent_transform * node->mTransformation;

        for (std::uint32_t mesh_index = 0; mesh_index < node->mNumMeshes; mesh_index++)
        {
            const aiMesh *mesh = scene->mMeshes[node->mMeshes[mesh_index]];
            const auto num_vertices = mesh->mNumVertices;
            const auto num_faces = mesh->mNumFaces;

            // Populate vertex attributes.
            std::vector<rerun::components::Position3D> positions(num_vertices);
            static_assert(sizeof(rerun::components::Position3D) == sizeof(aiVector3D));
            std::memcpy(positions.data(), mesh->mVertices, num_vertices * sizeof(aiVector3D));

            std::vector<rerun::components::Vector3D> normals;
            static_assert(sizeof(rerun::components::Vector3D) == sizeof(aiVector3D));

            if (mesh->HasNormals())
            {
                normals.resize(num_vertices);
                std::memcpy(normals.data(), mesh->mNormals, num_vertices * sizeof(aiVector3D));
            }

            std::vector<rerun::components::Color> colors;

            if (mesh->HasVertexColors(0))
            {
                colors.resize(mesh->mNumVertices);

                for (std::uint32_t vertex = 0; vertex < mesh->mNumVertices; vertex++)
                {
                    colors[vertex] = rerun::components::Color(
                        static_cast<std::uint8_t>(mesh->mColors[0][vertex].r * 255),
                        static_cast<std::uint8_t>(mesh->mColors[0][vertex].g * 255),
                        static_cast<std::uint8_t>(mesh->mColors[0][vertex].b * 255),
                        static_cast<std::uint8_t>(mesh->mColors[0][vertex].a * 255));
                }
            }

            std::vector<rerun::components::Texcoord2D> texcoords;

            if (mesh->HasTextureCoords(0))
            {
                texcoords.reserve(num_vertices);

                for (std::uint32_t vertex = 0; vertex < mesh->mNumVertices; vertex++)
                {
                    texcoords.push_back(rerun::components::Texcoord2D(
                        mesh->mTextureCoords[0][vertex].x,
                        mesh->mTextureCoords[0][vertex].y));
                }
            }

            // Populate triangles.
            std::vector<rerun::components::TriangleIndices> triangle_indices;
            triangle_indices.reserve(num_faces);

            for (std::uint32_t face = 0; face < num_faces; face++)
            {
                triangle_indices.push_back(rerun::components::TriangleIndices(
                    mesh->mFaces[face].mIndices[0],
                    mesh->mFaces[face].mIndices[1],
                    mesh->mFaces[face].mIndices[2]));
            }

            log(entity_path + "/mesh_" + std::to_string(mesh_id++),
                to_transform(transform),
                rerun::archetypes::Mesh3D()
                    .with_vertex_positions(positions)
                    .with_vertex_normals(normals)
                    .with_vertex_colors(colors)
                    .with_vertex_texcoords(texcoords)
                    .with_triangle_indices(triangle_indices));
        }

        for (std::uint32_t child_index = 0; child_index < node->mNumChildren; child_index++)
        {
            log_assimp_node(entity_path, mesh_id, scene, node->mChildren[child_index], transform);
        }
    }

    void RobotDescriptionVisualizer::clear_robot_description(const std::string &entity_path, const urdf::LinkConstSharedPtr &link)
    {
        if (link->visual)
        {
            log(get_visuals_entity_path(entity_path), rerun::Clear::RECURSIVE);
        }

        for (const auto &child : link->child_links)
        {
            clear_robot_description(entity_path + "/" + child->name, child);
        }
    }

    std::string RobotDescriptionVisualizer::get_visuals_entity_path(const std::string &entity_path)
    {
        return entity_path + "/_visuals";
    }

    rerun::archetypes::Transform3D RobotDescriptionVisualizer::to_transform(aiMatrix4x4 matrix)
    {
        // Convert from Y-up (Assimp) to Z-up (ROS/Rerun).
        aiMatrix4x4 rotation_matrix;
        aiMatrix4x4::RotationX(M_PI / 2.0f, rotation_matrix);
        matrix = rotation_matrix * matrix;

        aiVector3D scaling;
        aiQuaternion rotation;
        aiVector3D position;
        matrix.Decompose(scaling, rotation, position);

        return rerun::archetypes::Transform3D()
            .with_translation({position.x, position.y, position.z})
            .with_rotation(rerun::Rotation3D(rerun::Quaternion::from_xyzw(rotation.x, rotation.y, rotation.z, rotation.w)))
            .with_scale({scaling.x, scaling.y, scaling.z});
    }
}

#include <pluginlib/class_list_macros.hpp>

PLUGINLIB_EXPORT_CLASS(sfg_rerun_bridge_core_plugins::RobotDescriptionVisualizer, sfg_rerun_bridge_core::VisualizerPluginBase)