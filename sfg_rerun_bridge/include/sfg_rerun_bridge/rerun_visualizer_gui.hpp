#pragma once

#include <rclcpp/rclcpp.hpp>

namespace sfg_rerun_bridge
{
    class RerunVisualizerGui
    {
    public:
        RerunVisualizerGui(rclcpp::Node *node, const std::string &identifier);
        void render();

    private:
        using ParameterValueVariant = std::variant<bool, std::int64_t, double, std::string>;

        struct Node
        {
            std::optional<rclcpp::Parameter> m_parameter;
            std::optional<ParameterValueVariant> m_value;
            std::map<std::string, Node> m_children;
        };

        void render_node(const std::string &name, RerunVisualizerGui::Node &node);
        std::vector<std::string> split_string(const std::string &str, char delimiter);

        rclcpp::Node *m_node;
        std::string m_identifier;
        Node m_root;
    };
}