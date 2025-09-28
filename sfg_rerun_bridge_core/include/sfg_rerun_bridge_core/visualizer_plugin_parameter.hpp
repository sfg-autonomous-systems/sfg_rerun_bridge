#pragma once

#include "sfg_rerun_bridge_core/visualizer_plugin_base.hpp"

namespace sfg_rerun_bridge_core
{
    template <typename ParameterType>
    struct VisualizerPluginParameter
    {
    public:
        template <typename DefaultValueType>
        void initialize(
            VisualizerPluginBase &visualizer_plugin_base,
            const std::string &name,
            const DefaultValueType &default_value,
            rcl_interfaces::msg::ParameterDescriptor descriptor);
        ParameterType get() const;

        template <typename ValueType>
        void set(ValueType &&value);

    private:
        std::string m_name;
        ParameterType m_value;
        VisualizerPluginBase *m_visualizer_plugin_base;
        std::mutex m_mutex;
    };
}

#include "sfg_rerun_bridge_core/visualizer_plugin_parameter.tpp"