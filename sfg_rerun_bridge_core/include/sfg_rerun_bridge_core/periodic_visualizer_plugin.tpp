#include "sfg_rerun_bridge_core/periodic_visualizer_plugin.hpp"

#include "sfg_rerun_bridge_core/constants.hpp"

namespace sfg_rerun_bridge_core
{
    template <typename Derived>
    void PeriodicVisualizerPlugin<Derived>::initialize_internal()
    {
        // Declare and retrieve ROS parameters.
        declare_parameter(
            constants::frequency_parameter_suffix,
            20.0,
            rcl_interfaces::msg::ParameterDescriptor()
                .set__description("The frequency [Hz] to call the callback function.")
                .set__floating_point_range({rcl_interfaces::msg::FloatingPointRange()
                                                .set__from_value(0.01)
                                                .set__to_value(100.0)}),
            [this](const rclcpp::Parameter &parameter)
            {
                std::lock_guard lock(m_mutex);
                initialize_timer();
            });

        std::lock_guard lock(m_mutex);
        initialize_timer();
    }

    template <typename Derived>
    void PeriodicVisualizerPlugin<Derived>::initialize_timer()
    {
        if (m_timer)
        {
            m_timer->cancel();
        }

        m_timer = m_node->create_wall_timer(
            std::chrono::duration<double>(1.0 / get_parameter(constants::frequency_parameter_suffix).as_double()),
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
            // We use CRTP to call the derived class's callback instead of a virtual function
            // because this way we save the overhead of a vtable lookup on every message.
            static_cast<Derived *>(this)->callback();
        }
        catch (const std::exception &exception)
        {
            RCLCPP_ERROR_THROTTLE(
                m_node->get_logger(),
                *(m_node->get_clock()),
                1000,
                "Visualizer '%s' of type '%s' threw an exception while invoking callback: %s",
                m_identifier.c_str(),
                m_plugin_name.c_str(),
                exception.what());
        }
    }
}