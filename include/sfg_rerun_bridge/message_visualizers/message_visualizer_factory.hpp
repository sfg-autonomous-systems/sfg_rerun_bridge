#pragma once

#include "sfg_rerun_bridge/message_visualizers/message_visualizer_handle.hpp"
#include "sfg_utils/cpp_utils.hpp"

#include <functional>
#include <map>
#include <memory>
#include <string>

#define SFG_RERUN_BRIDGE__REGISTER_MESSAGE_VISUALIZER(MessageVisualizer)                                                                                                \
    namespace                                                                                                                                                           \
    {                                                                                                                                                                   \
        template <typename Tuple, std::size_t... Is>                                                                                                                    \
        std::vector<std::string> get_msg_types_impl(std::index_sequence<Is...>)                                                                                         \
        {                                                                                                                                                               \
            return {rosidl_generator_traits::name<typename std::tuple_element<Is, Tuple>::type>()...};                                                                  \
        }                                                                                                                                                               \
                                                                                                                                                                        \
        template <typename Tuple>                                                                                                                                       \
        std::vector<std::string> get_msg_types()                                                                                                                        \
        {                                                                                                                                                               \
            return get_msg_types_impl<Tuple>(std::make_index_sequence<std::tuple_size<Tuple>::value>{});                                                                \
        }                                                                                                                                                               \
                                                                                                                                                                        \
        const bool enrolled = []()                                                                                                                                      \
        {                                                                                                                                                               \
            sfg_rerun_bridge::message_visualizers::MessageVisualizerFactory::instance().enroll(                                                                         \
                sfg_utils::get_type_name<MessageVisualizer>(),                                                                                                          \
                get_msg_types<typename MessageVisualizer::MsgTypesTuple>(),                                                                                             \
                [](rerun::RecordingStream &stream, rclcpp::Node &node, tf2_ros::Buffer *tf_buffer, const std::vector<std::string> &topic_names, const rclcpp::QoS &qos) \
                {                                                                                                                                                       \
                    return std::make_unique<MessageVisualizer>(stream, node, tf_buffer, topic_names, qos);                                                              \
                });                                                                                                                                                     \
                                                                                                                                                                        \
            return true;                                                                                                                                                \
        }();                                                                                                                                                            \
    }

namespace sfg_rerun_bridge::message_visualizers
{
    class MessageVisualizerFactory
    {
    public:
        using FactoryFunction = std::function<std::unique_ptr<MessageVisualizerBase>(
            rerun::RecordingStream &,
            rclcpp::Node &,
            tf2_ros::Buffer *tf_buffer,
            const std::vector<std::string> &,
            const rclcpp::QoS &qos)>;

        struct MessageVisualizerInfo
        {
            std::string name;
            std::vector<std::string> msg_types;
            FactoryFunction factory;
        };

        static MessageVisualizerFactory &instance();

        void enroll(
            const std::string &name,
            const std::vector<std::string> &msg_types,
            FactoryFunction factory);

        template <typename MessageVisualizerType>
        std::unique_ptr<MessageVisualizerHandle> create(
            rerun::RecordingStream &stream,
            rclcpp::Node &node,
            tf2_ros::Buffer *tf_buffer,
            const std::vector<std::string> &topic_names,
            const rclcpp::QoS &qos) const;

        std::unique_ptr<MessageVisualizerHandle> create(
            const std::string &name,
            rerun::RecordingStream &stream,
            rclcpp::Node &node,
            tf2_ros::Buffer *tf_buffer,
            const std::vector<std::string> &topic_names,
            const rclcpp::QoS &qos) const;

        std::vector<MessageVisualizerInfo> get_infos() const;
        std::vector<MessageVisualizerInfo> get_infos(const std::set<std::string> &msg_types) const;
        std::vector<MessageVisualizerInfo> get_infos(const std::string &prefix) const;

    private:
        MessageVisualizerFactory() = default;

        std::map<std::string, MessageVisualizerInfo> m_message_visualizers;
        std::map<std::set<std::string>, std::vector<std::string>> m_msg_types_to_names;
    };
}

#include "sfg_rerun_bridge/message_visualizers/message_visualizer_factory.tpp"