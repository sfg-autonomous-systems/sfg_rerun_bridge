#pragma once

#include <rclcpp/rclcpp.hpp>

#include "sfg_rerun_bridge/gui_elements/gui_element.hpp"
#include "sfg_rerun_bridge/gui_elements/ros_parameters/parameter_flags.hpp"

namespace sfg_rerun_bridge::gui_elements::ros_parameters
{
    template <typename ValueType>
    class Parameter : public GuiElement
    {
    public:
        Parameter(
            rclcpp::Node *node,
            rclcpp::ParameterEventHandler *parameter_event_handler,
            const rclcpp::Parameter &parameter,
            const std::string &display_name,
            ParameterFlags flags = ParameterFlags::None);
        virtual ~Parameter() override;
        Parameter(const Parameter &) = delete;
        Parameter &operator=(const Parameter &) = delete;
        Parameter(Parameter &&) = default;
        Parameter &operator=(Parameter &&) = default;

    protected:
        void render_internal() override final;
        virtual bool render_value() = 0;
        void parameter_changed_callback(const rclcpp::Parameter &parameter);

        rclcpp::Node *m_node;
        rclcpp::Parameter m_parameter;
        ValueType m_display_value;

    private:
        rclcpp::ParameterEventHandler *m_parameter_event_handler;
        rclcpp::ParameterCallbackHandle::SharedPtr m_parameter_callback_handle;
        const std::string m_display_name;
        const ParameterFlags m_flags;
    };
}

#include "sfg_rerun_bridge/gui_elements/ros_parameters/parameter.tpp"