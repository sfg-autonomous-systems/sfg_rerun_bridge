#include "sfg_rerun_bridge_core_plugins/robot_description_visualizer.hpp"

#include <algorithm>
#include <ament_index_cpp/get_package_share_directory.hpp>
#include <assimp/Importer.hpp>
#include <assimp/postprocess.h>
#include <cctype>
#include <filesystem>
#include <regex>
#include <stdexcept>

namespace sfg_rerun_bridge_core_plugins
{
    void RobotDescriptionVisualizer::initialize()
    {
        m_frame_id_prefix.initialize(
            *this,
            "frame_id_prefix",
            std::string(""),
            rcl_interfaces::msg::ParameterDescriptor());

        m_override_mesh_materials.initialize(
            *this,
            "override_mesh_materials",
            false,
            rcl_interfaces::msg::ParameterDescriptor()
                .set__description("If true, the URDF <material> color replaces the base color of the mesh's own materials."));
    }

    void RobotDescriptionVisualizer::callback(const std_msgs::msg::String::ConstSharedPtr &msg)
    {
        if (!m_model.initString(msg->data))
        {
            return;
        }

        set_time();

        for (const auto &[name, link] : m_model.links_)
        {
            log_link(rerun::escape_entity_path_part(name), link);
        }
    }

    rerun::Transform3D RobotDescriptionVisualizer::to_transform(aiMatrix4x4 matrix)
    {
        aiVector3D scaling;
        aiQuaternion rotation;
        aiVector3D position;
        matrix.Decompose(scaling, rotation, position);

        return rerun::Transform3D()
            .with_translation({position.x, position.y, position.z})
            .with_rotation(rerun::Rotation3D(rerun::Quaternion::from_xyzw(rotation.x, rotation.y, rotation.z, rotation.w)))
            .with_scale({scaling.x, scaling.y, scaling.z});
    }

    std::string RobotDescriptionVisualizer::resolve_mesh_path(const std::string &mesh_filename)
    {
        if (mesh_filename.rfind("package://", 0) != 0)
        {
            return mesh_filename;
        }

        static const std::regex mesh_filename_regex(R"(package://([^/]+)/(.*))");
        std::smatch match;

        if (!std::regex_match(mesh_filename, match, mesh_filename_regex))
        {
            throw std::runtime_error("Could not parse mesh filename '" + mesh_filename + "'.");
        }

        auto package_name = match[1].str();
        auto package_relative_path = match[2].str();
        auto package_share_directory = ament_index_cpp::get_package_share_directory(package_name);
        return package_share_directory + "/" + package_relative_path;
    }

    std::optional<rerun::components::Color> RobotDescriptionVisualizer::to_urdf_material_color(const urdf::VisualConstSharedPtr &visual)
    {
        auto material = visual->material;

        if (!material)
        {
            return std::nullopt;
        }

        return rerun::components::Color(
            static_cast<std::uint8_t>(material->color.r * 255),
            static_cast<std::uint8_t>(material->color.g * 255),
            static_cast<std::uint8_t>(material->color.b * 255),
            static_cast<std::uint8_t>(material->color.a * 255));
    }

    void RobotDescriptionVisualizer::log_link(const std::string &entity_path, const urdf::LinkConstSharedPtr &link)
    {
        auto visual = link->visual;

        if (!visual)
        {
            return;
        }

        log(entity_path, rerun::Transform3D().with_parent_frame(m_frame_id_prefix.get() + link->name));
        auto visuals_entity_path = get_visuals_entity_path(entity_path);

        if (visual->geometry->type == urdf::Geometry::MESH)
        {
            log_mesh(visuals_entity_path, visual);
        }
        else
        {
            log_primitive(visuals_entity_path, visual);
        }
    }

    void RobotDescriptionVisualizer::log_primitive(const std::string &entity_path, const urdf::VisualConstSharedPtr &visual)
    {
        auto position = rerun::components::Translation3D(
            static_cast<float>(visual->origin.position.x),
            static_cast<float>(visual->origin.position.y),
            static_cast<float>(visual->origin.position.z));
        auto rotation = rerun::Quaternion::from_xyzw(
            static_cast<float>(visual->origin.rotation.x),
            static_cast<float>(visual->origin.rotation.y),
            static_cast<float>(visual->origin.rotation.z),
            static_cast<float>(visual->origin.rotation.w));

        auto geometry = visual->geometry;
        auto color = to_urdf_material_color(visual).value_or(rerun::components::Color(200, 200, 200, 255));

        switch (geometry->type)
        {
            case urdf::Geometry::BOX:
            {
                auto box = std::dynamic_pointer_cast<urdf::Box>(geometry);
                auto half_size = rerun::components::HalfSize3D(
                    static_cast<float>(box->dim.x / 2.0),
                    static_cast<float>(box->dim.y / 2.0),
                    static_cast<float>(box->dim.z / 2.0));

                log(entity_path,
                    rerun::Boxes3D()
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

                log(entity_path,
                    rerun::Ellipsoids3D()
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

                log(entity_path,
                    rerun::Cylinders3D()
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

        if (mesh->filename.empty())
        {
            return;
        }

        auto mesh_filepath = resolve_mesh_path(mesh->filename);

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

        log(entity_path, rerun::Transform3D().with_translation(position).with_rotation(rotation).with_scale(scale));

        auto extension = std::filesystem::path(mesh_filepath).extension().string();
        std::transform(extension.begin(), extension.end(), extension.begin(), [](unsigned char c)
                       { return static_cast<char>(std::tolower(c)); });

        if (extension == ".glb")
        {
            log_glb_asset(entity_path, mesh_filepath, visual);
        }
        else
        {
            log_assimp_mesh(entity_path, mesh_filepath);
        }
    }

    void RobotDescriptionVisualizer::log_glb_asset(const std::string &entity_path, const std::string &mesh_filepath, const urdf::VisualConstSharedPtr &visual)
    {
        auto result = rerun::Asset3D::from_file_path(mesh_filepath);
        if (result.is_err())
        {
            throw std::runtime_error("Could not load mesh from file '" + mesh_filepath + "': " + result.error.description);
        }
        auto asset = std::move(result.value);

        if (m_override_mesh_materials.get())
        {
            if (auto color = to_urdf_material_color(visual))
            {
                // Replaces the base color factor of every material in the asset. Textures are multiplied by it.
                asset = std::move(asset).with_albedo_factor(rerun::components::AlbedoFactor(color->rgba));
            }
        }
        log(entity_path + "/asset", asset);
    }

    void RobotDescriptionVisualizer::log_assimp_mesh(const std::string &entity_path, const std::string &mesh_filepath)
    {
        Assimp::Importer importer;
        const aiScene *scene = importer.ReadFile(mesh_filepath, aiProcess_Triangulate);

        if (!scene)
        {
            throw std::runtime_error("Could not load mesh from file '" + mesh_filepath + "': " + importer.GetErrorString());
        }

        std::uint32_t mesh_id = 0;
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
                RobotDescriptionVisualizer::to_transform(transform),
                rerun::Mesh3D()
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

    std::string RobotDescriptionVisualizer::get_visuals_entity_path(const std::string &entity_path)
    {
        return entity_path + "/visuals";
    }
}

#include <pluginlib/class_list_macros.hpp>

PLUGINLIB_EXPORT_CLASS(sfg_rerun_bridge_core_plugins::RobotDescriptionVisualizer, sfg_rerun_bridge_core::VisualizerPluginBase)
