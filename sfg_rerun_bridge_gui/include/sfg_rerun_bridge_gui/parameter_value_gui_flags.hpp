#pragma once

#include <cctype>
#if __has_include(<magic_enum/magic_enum_bitwise.hpp>)
#include <magic_enum/magic_enum_bitwise.hpp>
#endif
#include <magic_enum/magic_enum_flags.hpp>

namespace sfg_rerun_bridge_gui
{
    enum class ParameterValueGuiFlags : std::uint64_t
    {
        ReadOnly = 1 << 0,

        None = 0,
        All = ReadOnly
    };
}

template <>
struct magic_enum::customize::enum_range<sfg_rerun_bridge_gui::ParameterValueGuiFlags>
{
    static constexpr auto is_flags = true;
};
