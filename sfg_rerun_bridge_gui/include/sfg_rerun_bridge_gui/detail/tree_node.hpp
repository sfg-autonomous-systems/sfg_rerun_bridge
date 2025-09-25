#pragma once

namespace sfg_rerun_bridge_gui::detail
{
    template <typename LeafType>
    struct TreeNode
    {
        std::optional<LeafType> m_value;
        std::map<std::string, TreeNode<LeafType>> m_children;
    };
}