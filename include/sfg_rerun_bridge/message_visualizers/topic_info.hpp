#pragma once

#include <string>

namespace sfg_rerun_bridge::message_visualizers
{
    struct TopicInfo
    {
        std::string topic_name;
        std::string msg_type;
    };
}