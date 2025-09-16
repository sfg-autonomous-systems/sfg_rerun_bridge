#include "sfg_rerun_bridge_core/parameter_utils.hpp"

#include "sfg_rerun_bridge_core/rerun_bridge_core_constants.hpp"

namespace sfg_rerun_bridge_core
{
    bool is_local_parameter(const std::string &name)
    {
        return name[0] == '.';
    }

    std::string get_visualizer_parameter_namespace(const std::string &identifier)
    {
        return visualizer_parameters_namespace + identifier;
    }

    std::string get_visualizer_parameter_name(const std::string &identifier, const std::string &name)
    {
        return is_local_parameter(name) ? get_visualizer_parameter_namespace(identifier) + name : name;
    }
}