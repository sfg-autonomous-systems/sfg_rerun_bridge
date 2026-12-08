#pragma once

#include <string>
#include <unordered_set>

#include "sfg_rerun_bridge_core/periodic_visualizer_plugin.hpp"
#include "sfg_rerun_bridge_core/visualizer_plugin_parameter.hpp"

namespace sfg_rerun_bridge_core_plugins
{
    class TfTreeVisualizer : public sfg_rerun_bridge_core::PeriodicVisualizerPlugin<TfTreeVisualizer>
    {
    public:
        static inline const double s_frequency = 20.0;

        void initialize() override;
        void callback();
        void clear() override;

    private:
        void log_tree(std::string entity_path, const std::string &parent_frame_id, const std::string &child_frame_id);
        std::string get_child_entity_name(const std::string &parent_frame_id, const std::string &child_frame_id);

        // ROS parameters
        sfg_rerun_bridge_core::VisualizerPluginParameter<double> m_axis_length;

        std::string m_old_reference_frame_id;
        std::vector<std::string> m_frame_ids;
        std::unordered_map<std::string, std::vector<std::string>> m_parent_to_children;
        std::unordered_set<std::string> m_logged_entity_paths;
    };
}