#include "sfg_rerun_bridge_core/visualizer_plugin_base.hpp"

#include <regex>
#include <rerun/archetypes/clear.hpp>

#include "sfg_rerun_bridge_core/constants.hpp"

namespace sfg_rerun_bridge_core
{
    void VisualizerPluginBase::clear()
    {
        set_time();
        {
            std::lock_guard lock(m_mutex);

            for (const auto &entity_path : m_logged_entity_paths)
            {
                // Do not use 'log()' here, because it would add back the entity path to 'm_logged_entity_paths'.
                m_context.m_recording_stream->log(entity_path, rerun::Clear::FLAT);
            }
            m_logged_entity_paths.clear();
        }
    }

    void VisualizerPluginBase::initialize()
    {
    }

    void VisualizerPluginBase::set_time(std::chrono::nanoseconds timestamp) const
    {
        m_context.m_recording_stream->set_time_timestamp("ros_time", std::chrono::time_point<std::chrono::nanoseconds>(timestamp));
    }

    void VisualizerPluginBase::set_time(std::int32_t seconds, std::uint32_t nanosecs) const
    {
        set_time(std::chrono::seconds(seconds) + std::chrono::nanoseconds(nanosecs));
    }

    void VisualizerPluginBase::set_time() const
    {
        set_time(std::chrono::nanoseconds(m_context.m_node->now().nanoseconds()));
    }

    VisualizerPluginBase::PluginInitializationGuard::PluginInitializationGuard(bool &flag) : m_flag(flag)
    {
        m_flag = true;
    }

    VisualizerPluginBase::PluginInitializationGuard::~PluginInitializationGuard()
    {
        m_flag = false;
    }

    void VisualizerPluginBase::initialize_internal(
        const std::string &plugin_name,
        const std::string &identifier,
        VisualizerPluginContext context,
        const std::unordered_map<std::string, rclcpp::ParameterValue> &initial_parameters)
    {
        if (!std::regex_match(identifier, std::regex(constants::identifier_regex)))
        {
            throw std::invalid_argument("The identifier '" + identifier + "' is invalid. It has to match the regex '" + constants::identifier_regex + "'.");
        }

        m_plugin_name = plugin_name;
        m_identifier = identifier;
        m_context = context;
        m_subscription_options.callback_group = m_context.m_node->create_callback_group(rclcpp::CallbackGroupType::MutuallyExclusive);
        m_parameter_event_callback_handle = m_context.m_parameter_event_handler->add_parameter_event_callback(std::bind(&VisualizerPluginBase::parameter_event_callback, this, std::placeholders::_1));
        m_initial_parameters = initial_parameters;

        try
        {
            // Declare and retrieve ROS parameters.
            // We cannot make this parameter read-only because rclcpp does not allow undeclaring
            // read-only parameters, and we need to undeclare all plugin parameters in cleanup().
            m_plugin_name = declare_parameter(
                                constants::plugin_name_parameter_suffix,
                                m_plugin_name,
                                rcl_interfaces::msg::ParameterDescriptor()
                                    .set__description("The name of the plugin. Do not change this value.")
                                    .set__additional_constraints("plugin_flags:=ReadOnly"))
                                .as_string();

            PluginInitializationGuard guard(m_initializing);
            // We initialize the concrete plugin before we initialize the intermediate base class
            // because once the intermediate base class is initialized, timer/subscription callbacks
            // might already get called.
            initialize();
            initialize_internal();
        }
        catch (...)
        {
            cleanup();
            throw;
        }
    }

    void VisualizerPluginBase::cleanup()
    {
        // Remove the parameter callbacks first, so they cannot create new subscriptions or timers
        // during teardown. This waits for a running parameter callback to finish, because the
        // ParameterEventHandler holds its mutex while it invokes callbacks.
        m_context.m_parameter_event_handler->remove_parameter_event_callback(m_parameter_event_callback_handle);

        {
            // Taking the guard waits for a running subscription/timer callback to finish. Once
            // 'm_destroyed' is true, callbacks that are still queued in the executor return without
            // touching this plugin, so it is safe to destroy it afterwards.
            std::lock_guard lock(m_callback_guard->m_mutex);
            m_callback_guard->m_destroyed = true;
            clear();
        }

        std::lock_guard lock(m_mutex);

        for (const auto &[name, _] : m_declared_parameters)
        {
            m_context.m_node->undeclare_parameter(name);
        }
    }

    std::string VisualizerPluginBase::get_entity_base_path() const
    {
        return rerun::escape_entity_path_part(m_identifier);
    }

    std::string VisualizerPluginBase::get_absolute_entity_path(const std::string &relative_entity_path) const
    {
        if (relative_entity_path.empty())
        {
            return get_entity_base_path();
        }

        if (relative_entity_path.front() == '/')
        {
            throw std::invalid_argument("The entity path '" + relative_entity_path + "' has to be relative to the plugin's root entity.");
        }
        return get_entity_base_path() + "/" + relative_entity_path;
    }

    void VisualizerPluginBase::parameter_changed_callback(const rclcpp::Parameter &parameter)
    {
        std::function<void(const rclcpp::Parameter &)> callback;
        {
            std::lock_guard lock(m_mutex);
            auto iterator = m_declared_parameters.find(parameter.get_name());

            if (iterator == m_declared_parameters.end())
            {
                return;
            }

            if (!iterator->second)
            {
                return;
            }
            callback = iterator->second;
        }
        callback(parameter);
    }

    void VisualizerPluginBase::parameter_event_callback(const rcl_interfaces::msg::ParameterEvent &event)
    {
        if (event.node != m_context.m_node->get_fully_qualified_name())
        {
            return;
        }

        for (const auto &parameter : event.changed_parameters)
        {
            parameter_changed_callback(rclcpp::Parameter::from_parameter_msg(parameter));
        }
    }
}
