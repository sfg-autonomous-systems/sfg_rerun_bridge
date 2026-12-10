#include "sfg_rerun_bridge_core/periodic_visualizer_plugin.hpp"

#include "sfg_rerun_bridge_core/constants.hpp"

#define STRINGIFY(x) #x

namespace sfg_rerun_bridge_core
{
    template <typename DerivedType>
    void PeriodicVisualizerPlugin<DerivedType>::initialize_internal()
    {
        static_assert(
            std::is_same_v<decltype(DerivedType::s_frequency), const double>,
            STRINGIFY(DerivedType::s_frequency) " must be of type '" STRINGIFY(const double) "'.");

        // Declare and retrieve ROS parameters.
        auto frequency = declare_parameter(
                             constants::frequency_parameter_suffix,
                             DerivedType::s_frequency,
                             rcl_interfaces::msg::ParameterDescriptor()
                                 .set__description("The frequency [Hz] to call the callback function.")
                                 .set__floating_point_range({rcl_interfaces::msg::FloatingPointRange()
                                                                 .set__from_value(0.01)
                                                                 .set__to_value(100.0)}),
                             [this](const rclcpp::Parameter &parameter)
                             {
                                 {
                                     std::lock_guard lock(m_periodic_mutex);
                                     m_frequency = parameter.as_double();
                                 }
                                 initialize_timer();
                             })
                             .as_double();
        {
            std::lock_guard lock(m_periodic_mutex);
            m_frequency = frequency;
        }
        initialize_timer();
    }

    template <typename DerivedType>
    void PeriodicVisualizerPlugin<DerivedType>::initialize_timer()
    {
        std::lock_guard lock(m_periodic_mutex);

        if (m_timer)
        {
            m_timer->cancel();
        }

        m_timer = m_context.m_node->create_wall_timer(
            std::chrono::duration<double>(1.0 / m_frequency),
            make_guarded_callback<>(
                [this]()
                {
                    invoke_callback();
                }),
            m_subscription_options.callback_group);
    }

    template <typename DerivedType>
    void PeriodicVisualizerPlugin<DerivedType>::invoke_callback()
    {
        try
        {
            // We use CRTP to call the derived class's callback instead of a virtual function
            // because this way we save the overhead of a vtable lookup on every message.
            static_cast<DerivedType *>(this)->callback();
        }
        catch (const std::exception &exception)
        {
            RCLCPP_ERROR_THROTTLE(
                m_context.m_node->get_logger(),
                *(m_context.m_node->get_clock()),
                1000,
                "Visualizer '%s' of type '%s' threw an exception while invoking callback: %s",
                m_identifier.c_str(),
                m_plugin_name.c_str(),
                exception.what());
        }
    }
}

#undef STRINGIFY
