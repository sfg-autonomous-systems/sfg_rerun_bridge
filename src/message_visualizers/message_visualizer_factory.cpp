#include "sfg_rerun_bridge/message_visualizers/message_visualizer_factory.hpp"

namespace sfg_rerun_bridge::message_visualizers
{
    MessageVisualizerFactory &MessageVisualizerFactory::instance()
    {
        static MessageVisualizerFactory instance;
        return instance;
    }

    void MessageVisualizerFactory::enroll(const std::string &name, const std::vector<std::string> &msg_types, FactoryFunction factory)
    {
        if (m_message_visualizers.find(name) != m_message_visualizers.end())
        {
            throw std::runtime_error("Message visualizer '" + name + "' is already registered.");
        }

        m_message_visualizers[name] = {name, msg_types, factory};
        m_msg_types_to_names[std::set<std::string>(msg_types.begin(), msg_types.end())].push_back(name);
    }

    std::unique_ptr<MessageVisualizerHandle> MessageVisualizerFactory::create(
        const std::string &name,
        rerun::RecordingStream &stream,
        rclcpp::Node &node,
        tf2_ros::Buffer *tf_buffer,
        const std::string &ns) const
    {
        auto iterator = m_message_visualizers.find(name);

        if (iterator == m_message_visualizers.end())
        {
            throw std::runtime_error("Message visualizer '" + name + "' is not registered.");
        }

        auto implementation = iterator->second.factory(stream, node, tf_buffer, ns);
        return std::unique_ptr<MessageVisualizerHandle>(new MessageVisualizerHandle(std::move(implementation)));
    }

    std::vector<MessageVisualizerFactory::MessageVisualizerInfo> MessageVisualizerFactory::get_infos() const
    {
        std::vector<MessageVisualizerInfo> infos;
        infos.reserve(m_message_visualizers.size());

        for (const auto &[name, info] : m_message_visualizers)
        {
            infos.push_back(info);
        }
        return infos;
    }

    std::vector<MessageVisualizerFactory::MessageVisualizerInfo> MessageVisualizerFactory::get_infos(const std::set<std::string> &msg_types) const
    {
        std::vector<MessageVisualizerInfo> infos;

        if (auto iterator = m_msg_types_to_names.find(msg_types); iterator != m_msg_types_to_names.end())
        {
            for (const auto &name : iterator->second)
            {
                infos.push_back(m_message_visualizers.at(name));
            }
        }
        return infos;
    }

    std::vector<MessageVisualizerFactory::MessageVisualizerInfo> MessageVisualizerFactory::get_infos(const std::string &prefix) const
    {
        std::vector<MessageVisualizerInfo> infos;

        for (const auto &[name, info] : m_message_visualizers)
        {
            if (name.rfind(prefix, 0) == 0)
            {
                infos.push_back(info);
            }
        }
        return infos;
    }
}