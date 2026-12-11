#include "sfg_rerun_bridge_core_plugins/robot_description_visualizer.hpp"

#include <algorithm>
#include <ament_index_cpp/get_package_share_directory.hpp>
#include <assimp/Importer.hpp>
#include <assimp/postprocess.h>
#include <cctype>
#include <cmath>
#include <filesystem>
#include <opencv2/imgcodecs.hpp>
#include <opencv2/imgproc.hpp>
#include <rclcpp/logging.hpp>
#include <regex>
#include <stdexcept>

#define STRINGIFY(x) #x

namespace sfg_rerun_bridge_core_plugins
{
    namespace detail
    {
        // Loads the base color texture of an Assimp material, either embedded in the mesh file or from an
        // external image file next to the mesh file.
        std::optional<cv::Mat> load_texture(
            const aiScene *scene,
            const aiMaterial *material,
            const std::filesystem::path &mesh_filepath)
        {
            auto texture_path = aiString();

            if (material->GetTexture(aiTextureType_BASE_COLOR, 0, &texture_path) != AI_SUCCESS &&
                material->GetTexture(aiTextureType_DIFFUSE, 0, &texture_path) != AI_SUCCESS)
            {
                return std::nullopt;
            }

            auto logger = rclcpp::get_logger(STRINGIFY(RobotDescriptionVisualizer));
            auto image = cv::Mat();

            if (const auto embedded_texture = scene->GetEmbeddedTexture(texture_path.C_Str()))
            {
                if (embedded_texture->mHeight == 0)
                {
                    // The image is compressed (e.g. PNG or JPEG) and 'mWidth' is its size in bytes.
                    auto buffer = cv::Mat(1, static_cast<int>(embedded_texture->mWidth), CV_8UC1, embedded_texture->pcData);
                    image = cv::imdecode(buffer, cv::IMREAD_UNCHANGED);
                }
                else
                {
                    // The image is uncompressed and consists of aiTexel, which are 8-bit BGRA.
                    image = cv::Mat(
                                static_cast<int>(embedded_texture->mHeight),
                                static_cast<int>(embedded_texture->mWidth),
                                CV_8UC4,
                                embedded_texture->pcData)
                                .clone();
                }
            }
            else
            {
                image = cv::imread((mesh_filepath.parent_path() / texture_path.C_Str()).string(), cv::IMREAD_UNCHANGED);
            }

            if (image.empty())
            {
                RCLCPP_WARN(logger, "Could not load texture '%s' of mesh '%s'.", texture_path.C_Str(), mesh_filepath.c_str());
                return std::nullopt;
            }

            if (image.depth() == CV_16U)
            {
                image.convertTo(image, CV_8U, 255.0 / 65535.0);
            }
            else if (image.depth() != CV_8U)
            {
                RCLCPP_WARN(logger, "Texture '%s' of mesh '%s' has an unsupported bit depth.", texture_path.C_Str(), mesh_filepath.c_str());
                return std::nullopt;
            }

            switch (image.channels())
            {
                case 1:
                    cv::cvtColor(image, image, cv::COLOR_GRAY2RGB);
                    break;
                case 3:
                    cv::cvtColor(image, image, cv::COLOR_BGR2RGB);
                    break;
                case 4:
                    cv::cvtColor(image, image, cv::COLOR_BGRA2RGBA);
                    break;
                default:
                    RCLCPP_WARN(logger, "Texture '%s' of mesh '%s' has an unsupported number of channels.", texture_path.C_Str(), mesh_filepath.c_str());
                    return std::nullopt;
            }
            return image;
        }

        // Converts a linear color channel to sRGB using the sRGB transfer function defined in IEC 61966-2-1
        // (see https://en.wikipedia.org/wiki/SRGB#Transfer_function_(%22gamma%22)).
        float linear_to_srgb(float value)
        {
            value = std::clamp(value, 0.0f, 1.0f);
            return value <= 0.0031308f ? value * 12.92f : 1.055f * std::pow(value, 1.0f / 2.4f) - 0.055f;
        }
    }

    struct RobotDescriptionVisualizer::Albedo
    {
    public:
        std::optional<rerun::components::Color> m_color;
        std::optional<cv::Mat> m_texture;
    };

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
                .set__description("If true, the URDF material color replaces the base color of the mesh's own materials."));
    }

    void RobotDescriptionVisualizer::callback(const std_msgs::msg::String::ConstSharedPtr &msg)
    {
        if (!m_model.initString(msg->data))
        {
            return;
        }

        clear();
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

        static const auto mesh_filename_regex = std::regex(R"(package://([^/]+)/(.*))");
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

    std::optional<rerun::components::Color> RobotDescriptionVisualizer::to_color(const urdf::MaterialConstSharedPtr &material)
    {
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

    std::optional<rerun::components::Color> RobotDescriptionVisualizer::to_color(const aiMaterial *material)
    {
        // Assimp adds a placeholder material to files without materials.
        // Its color is arbitrary. Detect it by its name and ignore it.
        if (material->GetName() == aiString(AI_DEFAULT_MATERIAL_NAME))
        {
            return std::nullopt;
        }

        aiColor4D color;
        bool is_linear;

        // PBR formats (glTF) store the base color in linear space. Classic formats (DAE, OBJ, ...) store
        // the diffuse color, which is conventionally treated as sRGB.
        if (material->Get(AI_MATKEY_BASE_COLOR, color) == AI_SUCCESS)
        {
            is_linear = true;
        }
        else if (material->Get(AI_MATKEY_COLOR_DIFFUSE, color) == AI_SUCCESS)
        {
            is_linear = false;
        }
        else
        {
            return std::nullopt;
        }

        // Rerun colors are sRGB with linear alpha.
        if (is_linear)
        {
            color.r = detail::linear_to_srgb(color.r);
            color.g = detail::linear_to_srgb(color.g);
            color.b = detail::linear_to_srgb(color.b);
        }

        auto to_channel = [](float value)
        {
            return static_cast<std::uint8_t>(std::clamp(value, 0.0f, 1.0f) * 255.0f + 0.5f);
        };

        return rerun::components::Color(to_channel(color.r), to_channel(color.g), to_channel(color.b), to_channel(color.a));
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
        auto color = to_color(visual->material).value_or(rerun::components::Color(200, 200, 200, 255));

        auto geometry = visual->geometry;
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

        auto mesh_filepath = resolve_mesh_path(mesh->filename);
        auto extension = std::filesystem::path(mesh_filepath).extension().string();
        std::transform(extension.begin(), extension.end(), extension.begin(), [](unsigned char c)
                       { return static_cast<char>(std::tolower(c)); });
        if (extension == ".glb")
        {
            log_glb_asset(entity_path, mesh_filepath, visual->material);
        }
        else
        {
            log_assimp_mesh(entity_path, mesh_filepath, visual->material);
        }
    }

    void RobotDescriptionVisualizer::log_glb_asset(const std::string &entity_path, const std::string &mesh_filepath, const urdf::MaterialConstSharedPtr &material)
    {
        auto result = rerun::Asset3D::from_file_path(mesh_filepath);
        if (result.is_err())
        {
            throw std::runtime_error("Could not load mesh from file '" + mesh_filepath + "': " + result.error.description);
        }
        auto asset = std::move(result.value);

        if (m_override_mesh_materials.get())
        {
            if (auto color = to_color(material))
            {
                // Replaces the base color factor of every material in the asset. Textures are multiplied by it.
                asset = std::move(asset).with_albedo_factor(rerun::components::AlbedoFactor(color->rgba));
            }
        }
        log(entity_path + "/asset", asset);
    }

    void RobotDescriptionVisualizer::log_assimp_mesh(const std::string &entity_path, const std::string &mesh_filepath, const urdf::MaterialConstSharedPtr &material)
    {
        Assimp::Importer importer;
        // Flip the texture coordinates because Rerun's texture coordinate origin is the top left corner,
        // whereas Assimp's is the bottom left corner.
        const auto scene = importer.ReadFile(mesh_filepath, aiProcess_Triangulate | aiProcess_FlipUVs);

        if (!scene)
        {
            throw std::runtime_error("Could not load mesh from file '" + mesh_filepath + "': " + importer.GetErrorString());
        }

        std::uint32_t mesh_id = 0;
        auto override_color = m_override_mesh_materials.get() ? to_color(material) : std::nullopt;
        // Resolve the albedo of each material once, since meshes may share materials.
        auto albedos = std::vector<Albedo>();
        albedos.reserve(scene->mNumMaterials);
        for (std::uint32_t index = 0; index < scene->mNumMaterials; index++)
        {
            albedos.push_back(Albedo{
                override_color ? override_color : to_color(scene->mMaterials[index]),
                detail::load_texture(scene, scene->mMaterials[index], mesh_filepath)});
        }
        log_assimp_node(entity_path, mesh_id, scene, scene->mRootNode, aiMatrix4x4(), albedos);
    }

    void RobotDescriptionVisualizer::log_assimp_node(
        const std::string &entity_path,
        std::uint32_t &mesh_id,
        const aiScene *scene,
        const aiNode *node,
        aiMatrix4x4 parent_transform,
        const std::vector<Albedo> &albedos)
    {
        auto transform = parent_transform * node->mTransformation;

        for (std::uint32_t index = 0; index < node->mNumMeshes; index++)
        {
            const auto *mesh = scene->mMeshes[node->mMeshes[index]];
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

            const auto &albedo = albedos[mesh->mMaterialIndex];

            auto albedo_factors = std::vector<rerun::components::AlbedoFactor>();
            // The albedo factor multiplies the vertex colors and the texture. Its alpha channel sets the transparency of the whole mesh.
            if (albedo.m_color)
            {
                albedo_factors.emplace_back(albedo.m_color->rgba);
            }

            auto albedo_texture_buffers = std::vector<rerun::components::ImageBuffer>();
            auto albedo_texture_formats = std::vector<rerun::components::ImageFormat>();
            if (albedo.m_texture && !texcoords.empty())
            {
                const auto &texture = *albedo.m_texture;
                // Borrowing is safe because the texture outlives the log call below.
                albedo_texture_buffers.emplace_back(rerun::Collection<std::uint8_t>::borrow(texture.data, texture.total() * texture.elemSize()));
                albedo_texture_formats.emplace_back(
                    rerun::WidthHeight(static_cast<std::uint32_t>(texture.cols), static_cast<std::uint32_t>(texture.rows)),
                    texture.channels() == 4 ? rerun::ColorModel::RGBA : rerun::ColorModel::RGB,
                    rerun::ChannelDatatype::U8);
            }

            log(entity_path + "/mesh_" + std::to_string(mesh_id++),
                RobotDescriptionVisualizer::to_transform(transform),
                rerun::Mesh3D()
                    .with_vertex_positions(positions)
                    .with_vertex_normals(normals)
                    .with_vertex_colors(colors)
                    .with_vertex_texcoords(texcoords)
                    .with_triangle_indices(triangle_indices)
                    .with_many_albedo_factor(albedo_factors)
                    .with_many_albedo_texture_buffer(albedo_texture_buffers)
                    .with_many_albedo_texture_format(albedo_texture_formats));
        }

        for (std::uint32_t index = 0; index < node->mNumChildren; index++)
        {
            log_assimp_node(entity_path, mesh_id, scene, node->mChildren[index], transform, albedos);
        }
    }

    std::string RobotDescriptionVisualizer::get_visuals_entity_path(const std::string &entity_path)
    {
        return entity_path + "/visuals";
    }
}

#undef STRINGIFY

#include <pluginlib/class_list_macros.hpp>

PLUGINLIB_EXPORT_CLASS(sfg_rerun_bridge_core_plugins::RobotDescriptionVisualizer, sfg_rerun_bridge_core::VisualizerPluginBase)
