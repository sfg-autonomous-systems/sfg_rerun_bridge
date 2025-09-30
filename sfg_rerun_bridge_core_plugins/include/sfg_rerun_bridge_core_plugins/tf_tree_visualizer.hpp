#pragma once

#include "sfg_rerun_bridge_core/periodic_visualizer_plugin.hpp"

namespace sfg_rerun_bridge_core_plugins
{
    class TfTreeVisualizer : public sfg_rerun_bridge_core::PeriodicVisualizerPlugin<TfTreeVisualizer>
    {
    public:
        void callback();
        void clear() override;

    private:
        void visualize_tree(const std::string &entity_path, const std::string &parent_frame_id, const std::string &child_frame_id);

        std::vector<std::string> m_frame_ids;
        std::unordered_map<std::string, std::vector<std::string>> m_parent_to_children;
    };
}