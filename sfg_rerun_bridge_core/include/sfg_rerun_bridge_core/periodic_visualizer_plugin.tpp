#include "sfg_rerun_bridge_core/periodic_visualizer_plugin.hpp"

namespace sfg_rerun_bridge_core
{
    template <typename Derived>
    void PeriodicVisualizerPlugin<Derived>::initialize_internal(
        const std::string &plugin_name,
        const std::string &identifier,
        rerun::RecordingStream *recording_stream,
        rclcpp::Node *node,
        rclcpp::ParameterEventHandler *parameter_event_handler,
        tf2_ros::Buffer *tf_buffer,
        const std::unordered_map<std::string, rclcpp::ParameterValue> &initial_parameters)
    {
        VisualizerPluginTemplate<Derived>::initialize_internal(
            plugin_name,
            identifier,
            recording_stream,
            node,
            parameter_event_handler,
            tf_buffer,
            initial_parameters);

        initialize_timer();
    }

    template <typename Derived>
    void PeriodicVisualizerPlugin<Derived>::declare_parameters()
    {
        VisualizerPluginTemplate<Derived>::declare_parameters();

        this->declare_parameter(
            constants::frequency_parameter_suffix,
            20.0,
            rcl_interfaces::msg::ParameterDescriptor()
                .set__description("The frequency in Hz to call the callback function."));
    }

    template <typename Derived>
    void PeriodicVisualizerPlugin<Derived>::parameter_changed_callback(const rclcpp::Parameter &parameter)
    {
        VisualizerPluginTemplate<Derived>::parameter_changed_callback(parameter);

        if (parameter.get_name() == this->get_parameter_name(constants::frequency_parameter_suffix))
        {
            initialize_timer();
        }
    }

    template <typename Derived>
    void PeriodicVisualizerPlugin<Derived>::initialize_timer()
    {
        if (m_timer)
        {
            m_timer->cancel();
        }

        m_timer = this->m_node->create_wall_timer(
            std::chrono::duration<double>(1.0 / this->get_parameter(constants::frequency_parameter_suffix).as_double()),
            [this]()
            {
                invoke_callback();
            });
    }

    template <typename Derived>
    void PeriodicVisualizerPlugin<Derived>::invoke_callback()
    {
        try
        {
            callback();
        }
        catch (const std::exception &exception)
        {
            RCLCPP_ERROR_THROTTLE(
                this->m_node->get_logger(),
                *(this->m_node->get_clock()),
                1000,
                "Visualizer '%s' of type '%s' threw an exception while invoking callback: %s",
                this->get_identifier().c_str(),
                this->m_plugin_name.c_str(),
                exception.what());
        }
    }
}