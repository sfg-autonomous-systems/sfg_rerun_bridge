#pragma once

#define VISUALIZER_MANAGER_PARAMETERS_NAMESPACE "visualizer_manager."

namespace sfg_rerun_bridge_core::constants
{
    constexpr auto visualizer_manager_parameters_namespace = VISUALIZER_MANAGER_PARAMETERS_NAMESPACE;
    constexpr auto tf_reference_frame_id_parameter_name = VISUALIZER_MANAGER_PARAMETERS_NAMESPACE "tf.reference_frame_id";
    constexpr auto tf_lookup_timeout_parameter_name = VISUALIZER_MANAGER_PARAMETERS_NAMESPACE "tf.lookup_timeout";
    constexpr auto sync_policy_queue_size_parameter_name = VISUALIZER_MANAGER_PARAMETERS_NAMESPACE "sync_policy.queue_size";

    constexpr auto visualizer_parameters_namespace = "visualizers.";
    constexpr auto plugin_name_parameter_suffix = ".plugin_name";
    constexpr auto plugin_parameters_sub_namespace = ".plugin_parameters";
    constexpr auto entity_base_path_parameter_suffix = ".entity_base_path";
    constexpr auto frequency_parameter_suffix = ".frequency";
    constexpr auto topic_parameters_sub_namespace = ".topics";
    constexpr auto topic_name_parameter_name_suffix = ".name";
    constexpr auto topic_qos_parameters_sub_namespace = ".qos";

    constexpr auto identifier_regex = "[a-z][a-z0-9_]*";
    constexpr auto plugin_parameter_name_regex = "[a-z][a-z0-9_\\.]*";
    constexpr auto topic_parameter_name_regex = "[a-z][a-z0-9_]*";
}

#undef VISUALIZER_MANAGER_PARAMETERS_NAMESPACE