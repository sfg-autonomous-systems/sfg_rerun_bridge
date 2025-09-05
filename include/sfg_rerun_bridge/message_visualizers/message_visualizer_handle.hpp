#pragma once

#include <rclcpp/rclcpp.hpp>
#include <rerun.hpp>

#include "sfg_rerun_bridge/message_visualizers/message_visualizer_base.hpp"

namespace sfg_rerun_bridge::message_visualizers
{
    class MessageVisualizerFactory;

    class MessageVisualizerHandle
    {
        friend class MessageVisualizerFactory;

    public:
        ~MessageVisualizerHandle();
        void clear(bool recursive = true);

    private:
        MessageVisualizerHandle(std::unique_ptr<MessageVisualizerBase> implementation);

        std::unique_ptr<MessageVisualizerBase> m_implementation;
    };
}