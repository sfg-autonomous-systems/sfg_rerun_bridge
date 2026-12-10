#pragma once

#include <rclcpp/rclcpp.hpp>
#include <rerun.hpp>

#include "sfg_rerun_bridge_core/visualizer_plugin_base.hpp"

namespace sfg_rerun_bridge_core
{
    template <typename DerivedType>
    class PeriodicVisualizerPlugin : public VisualizerPluginBase
    {
    private:
        void initialize_internal() override;
        void initialize_timer();
        void invoke_callback();

        double m_frequency;
        rclcpp::TimerBase::SharedPtr m_timer;
        std::mutex m_periodic_mutex;
    };
}

#include "sfg_rerun_bridge_core/periodic_visualizer_plugin.tpp"
