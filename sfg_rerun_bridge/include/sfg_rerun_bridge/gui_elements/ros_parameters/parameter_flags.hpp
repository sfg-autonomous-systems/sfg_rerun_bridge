#pragma once

#include <cctype>
#include <magic_enum_flags.hpp>

namespace sfg_rerun_bridge::gui_elements::ros_parameters
{
    enum class ParameterFlags : std::uint64_t
    {
        ReadOnly = 1 << 0,

        None = 0,
        All = ReadOnly
    };
}

template <>
struct magic_enum::customize::enum_range<sfg_rerun_bridge::gui_elements::ros_parameters::ParameterFlags>
{
    static constexpr auto is_flags = true;
};