#include "sfg_rerun_bridge/message_visualizers/plugins/point_cloud2_visualizer.hpp"

#include <rerun/archetypes/clear.hpp>
#include <sensor_msgs/point_cloud2_iterator.hpp>

namespace sfg_rerun_bridge::message_visualizers::plugins
{
    void PointCloud2Visualizer::callback(const sensor_msgs::msg::PointCloud2::ConstSharedPtr &msg)
    {
        try
        {
            std::vector<rerun::Position3D> points;
            points.reserve(msg->width * msg->height);

            sensor_msgs::PointCloud2ConstIterator<float> iter_x(*msg, "x");
            sensor_msgs::PointCloud2ConstIterator<float> iter_y(*msg, "y");
            sensor_msgs::PointCloud2ConstIterator<float> iter_z(*msg, "z");

            while (iter_x != iter_x.end())
            {
                points.push_back({*iter_x, *iter_y, *iter_z});
                ++iter_x;
                ++iter_y;
                ++iter_z;
            }

            set_timestamp(msg->header.stamp.sec, msg->header.stamp.nanosec);
            m_recording_stream.log("", rerun::Points3D(std::move(points)));
        }
        catch (const std::exception &e)
        {
            RCLCPP_WARN(m_node.get_logger(), "Error processing PointCloud2: %s", e.what());
        }
    }

    void PointCloud2Visualizer::clear(bool recursive)
    {
        m_recording_stream.log("", rerun::archetypes::Clear(recursive));
    }
}

#include "sfg_rerun_bridge/message_visualizers/message_visualizer_factory.hpp"

SFG_RERUN_BRIDGE__REGISTER_MESSAGE_VISUALIZER(sfg_rerun_bridge::message_visualizers::plugins::PointCloud2Visualizer)