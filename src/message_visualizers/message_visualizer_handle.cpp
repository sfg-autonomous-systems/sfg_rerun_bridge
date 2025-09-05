#include "sfg_rerun_bridge/message_visualizers/message_visualizer_handle.hpp"

#include "sfg_rerun_bridge/message_visualizers/message_visualizer_factory.hpp"

#include <rerun/archetypes/clear.hpp>

namespace sfg_rerun_bridge::message_visualizers
{
    MessageVisualizerHandle::MessageVisualizerHandle(std::unique_ptr<MessageVisualizerBase> implementation)
        : m_implementation(std::move(implementation))
    {
    }

    MessageVisualizerHandle::~MessageVisualizerHandle()
    {
        m_implementation->clear();
        m_implementation->undeclare_parameters();
    }

    void MessageVisualizerHandle::clear(bool recursive)
    {
        m_implementation->clear(recursive);
    }

    void MessageVisualizerHandle::set_parameters(const std::vector<rclcpp::Parameter> &parameters)
    {
        m_implementation->set_parameters(parameters);
    }
}