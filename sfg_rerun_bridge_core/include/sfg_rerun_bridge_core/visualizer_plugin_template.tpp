#include "sfg_rerun_bridge_core/visualizer_plugin_template.hpp"

#include <regex>

#include "sfg_rerun_bridge_core/constants.hpp"
#include "sfg_utils/cpp_utils.hpp"

#define STRINGIFY(x) #x

namespace sfg_rerun_bridge_core
{
    template <typename Derived>
    void VisualizerPluginTemplate<Derived>::declare_plugin_parameters() {}

    template <typename Derived>
    template <typename ValueType, typename MemberType>
    auto VisualizerPluginTemplate<Derived>::declare_plugin_parameter(MemberType Derived::*member, const std::string &name, const ValueType &default_value, rcl_interfaces::msg::ParameterDescriptor descriptor)
    {
        if (!m_declaring_plugin_parameters)
        {
            throw std::runtime_error("You cannot declare plugin parameters outside the " STRINGIFY(declare_plugin_parameters()) " function.");
        }

        if (!std::regex_match(name, std::regex(constants::plugin_parameter_name_regex)))
        {
            throw std::invalid_argument("Parameter name '" + name + "' is invalid. It has to match the regex '" + constants::plugin_parameter_name_regex + "'.");
        }

        const auto parameter_name = constants::plugin_parameters_sub_namespace + ("." + name);

        return declare_parameter(
            parameter_name,
            default_value,
            descriptor,
            [&](const rclcpp::Parameter &parameter)
            {
                static_cast<Derived *>(this)->*member = parameter.get_value<ValueType>();
            });
    }

    template <typename Derived>
    VisualizerPluginTemplate<Derived>::DeclaringParametersGuard::DeclaringParametersGuard(bool &flag)
        : m_flag(flag)
    {
        m_flag = true;
    }

    template <typename Derived>
    VisualizerPluginTemplate<Derived>::DeclaringParametersGuard::~DeclaringParametersGuard()
    {
        m_flag = false;
    }

    template <typename Derived>
    void VisualizerPluginTemplate<Derived>::initialize_internal(
        const std::string &plugin_name,
        const std::string &identifier,
        rerun::RecordingStream *recording_stream,
        rclcpp::Node *node,
        rclcpp::ParameterEventHandler *parameter_event_handler,
        tf2_ros::Buffer *tf_buffer,
        const std::unordered_map<std::string, rclcpp::ParameterValue> &initial_parameters)
    {
        VisualizerPluginBase::initialize_internal(
            plugin_name,
            identifier,
            recording_stream,
            node,
            parameter_event_handler,
            tf_buffer,
            initial_parameters);

        // Declare and retrieve ROS parameters.
        try
        {
            auto guard = DeclaringParametersGuard(m_declaring_plugin_parameters);
            declare_plugin_parameters();
        }
        catch (const std::exception &exception)
        {
            RCLCPP_ERROR(
                m_node->get_logger(),
                "Visualizer '%s' of type '%s' threw an exception while declaring plugin parameters: %s",
                get_identifier().c_str(),
                m_plugin_name.c_str(),
                exception.what());
        }
    }
}

#undef STRINGIFY