#pragma once

#include <rclcpp/rclcpp.hpp>

#include "sfg_rerun_bridge/gui/base_gui_element.hpp"

namespace sfg_rerun_bridge::gui
{
    class RosParameterGui : public BaseGuiElement
    {
    public:
        RosParameterGui(
            rclcpp::Node *node,
            rclcpp::ParameterEventHandler *parameter_event_handler,
            const std::string &name,
            const std::string &display_name);
        virtual ~RosParameterGui() override;
        RosParameterGui(const RosParameterGui &) = delete;
        RosParameterGui &operator=(const RosParameterGui &) = delete;
        RosParameterGui(RosParameterGui &&) = default;
        RosParameterGui &operator=(RosParameterGui &&) = default;

    protected:
        void render_internal() override;

    private:
        using DisplayValue = std::variant<bool, std::int64_t, double, std::string>;

        void paramater_changed_callback(const rclcpp::Parameter &parameter);

        rclcpp::Node *m_node;
        rclcpp::ParameterEventHandler *m_parameter_event_handler;
        rclcpp::ParameterCallbackHandle::SharedPtr m_parameter_callback_handle;
        rclcpp::Parameter m_parameter;
        std::string m_display_name;
        DisplayValue m_display_value;
    };
}