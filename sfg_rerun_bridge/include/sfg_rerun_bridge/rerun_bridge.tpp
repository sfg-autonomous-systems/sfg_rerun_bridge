#include "sfg_rerun_bridge/rerun_bridge.hpp"

namespace sfg_rerun_bridge
{
    template <typename... Args>
    bool RerunBridge::add_visualizer(std::string &out_error, const std::string &plugin_name, const std::string &identifier, Args &&...args)
    {
        RCLCPP_INFO(this->get_logger(), "Request to add visualizer '%s' using plugin '%s'.", identifier.c_str(), plugin_name.c_str());

        try
        {
            m_rerun_visualizer_manager.create(
                plugin_name,
                identifier,
                std::forward<Args>(args)...);

            if (m_gui)
            {
                m_gui->add_visualizer_gui(identifier);
            }
        }
        catch (const std::exception &exception)
        {
            RCLCPP_ERROR(this->get_logger(), "%s", exception.what());
            out_error = exception.what();
            return false;
        }
        return true;
    }
}