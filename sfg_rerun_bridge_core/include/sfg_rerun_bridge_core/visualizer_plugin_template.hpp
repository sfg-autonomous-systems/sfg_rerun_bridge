#pragma once

#include <rclcpp/rclcpp.hpp>
#include <rerun.hpp>

#include "sfg_rerun_bridge_core/visualizer_plugin_base.hpp"

namespace sfg_rerun_bridge_core
{
    template <typename, typename...>
    class MessageVisualizerPlugin;

    template <typename>
    class PeriodicVisualizerPlugin;

    template <typename Derived>
    class VisualizerPluginTemplate : public VisualizerPluginBase
    {
        template <typename, typename...>
        friend class MessageVisualizerPlugin;

        template <typename>
        friend class PeriodicVisualizerPlugin;

    protected:
        virtual void declare_plugin_parameters();

        template <typename ValueType, typename MemberType>
        auto declare_plugin_parameter(MemberType Derived::*member, const std::string &name, const ValueType &default_value, rcl_interfaces::msg::ParameterDescriptor descriptor = {});

    private:
        class DeclaringParametersGuard
        {
        public:
            DeclaringParametersGuard(bool &flag);
            ~DeclaringParametersGuard();

        private:
            bool &m_flag;
        };

        void cleanup() override final;
        void declare_parameters() override;
        void parameter_changed_callback(const rclcpp::Parameter &parameter) override;

        template <size_t... Indices>
        void parameter_changed_callback_impl(std::index_sequence<Indices...>, const rclcpp::Parameter &parameter);

        std::unordered_map<std::string, std::function<void(const rclcpp::Parameter &)>> m_plugin_parameter_updaters;
        bool m_declaring_plugin_parameters;
    };
}

#include "sfg_rerun_bridge_core/visualizer_plugin_template.tpp"