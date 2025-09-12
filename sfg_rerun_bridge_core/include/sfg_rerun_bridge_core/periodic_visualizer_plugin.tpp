#include "sfg_rerun_bridge_core/periodic_visualizer_plugin.hpp"

namespace sfg_rerun_bridge_core
{
    template <typename Derived>
    void PeriodicVisualizerPlugin<Derived>::initialize(
        const std::string &name,
        rerun::RecordingStream *recording_stream,
        rclcpp::Node *node,
        rclcpp::ParameterEventHandler *parameter_event_handler,
        tf2_ros::Buffer *tf_buffer,
        const std::string &identifier,
        const std::map<std::string, rclcpp::ParameterValue> &initial_parameters)
    {
        RerunVisualizerPluginTemplate<Derived>::initialize(
            name,
            recording_stream,
            node,
            parameter_event_handler,
            tf_buffer,
            identifier,
            initial_parameters);

        initialize_timer();
    }

    template <typename Derived>
    void PeriodicVisualizerPlugin<Derived>::declare_parameters()
    {
        RerunVisualizerPluginTemplate<Derived>::declare_parameters();

        this->declare_parameter(s_frequency_parameter_suffix, "Frequency in Hz to call the callback function.", 1.0);
    }

    template <typename Derived>
    void PeriodicVisualizerPlugin<Derived>::parameter_changed_callback(const rclcpp::Parameter &parameter)
    {
        RerunVisualizerPluginTemplate<Derived>::parameter_changed_callback(parameter);

        if (parameter.get_name() == this->get_parameter_name(s_frequency_parameter_suffix))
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
            std::chrono::duration<double>(1.0 / this->get_parameter(s_frequency_parameter_suffix).as_double()),
            std::bind(&PeriodicVisualizerPlugin<Derived>::callback, this));
    }
}