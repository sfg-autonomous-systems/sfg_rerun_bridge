#pragma once

#include <string>

namespace sfg_rerun_bridge_core
{
    bool is_local_parameter(const std::string &name);
    std::string get_visualizer_parameter_namespace(const std::string &identifier);
    std::string get_visualizer_parameter_name(const std::string &identifier, const std::string &name);
}
