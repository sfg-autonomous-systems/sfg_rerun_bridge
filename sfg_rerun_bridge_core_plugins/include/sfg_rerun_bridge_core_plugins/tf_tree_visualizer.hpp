#pragma once

#include "sfg_rerun_bridge_core/periodic_visualizer_plugin.hpp"

namespace sfg_rerun_bridge_core_plugins
{
    class TfTreeVisualizer : public sfg_rerun_bridge_core::PeriodicVisualizerPlugin<TfTreeVisualizer>
    {
    public:
        using sfg_rerun_bridge_core::PeriodicVisualizerPlugin<TfTreeVisualizer>::PeriodicVisualizerPlugin;

        void callback() override;
        void clear(bool recursive) override;
    };
}