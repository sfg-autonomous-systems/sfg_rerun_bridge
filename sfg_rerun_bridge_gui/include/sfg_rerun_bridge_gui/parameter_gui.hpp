#pragma once

#include "sfg_rerun_bridge_gui/parameter_gui_base.hpp"

namespace sfg_rerun_bridge_gui
{
    template <typename ValueType>
    class ParameterGui : public ParameterGuiBase
    {
    public:
        ParameterGui();
        virtual ~ParameterGui() override;
        ParameterGui(const ParameterGui &) = delete;
        ParameterGui &operator=(const ParameterGui &) = delete;
        ParameterGui(ParameterGui &&) = default;
        ParameterGui &operator=(ParameterGui &&) = default;

        void initialize(
            rclcpp::Node *node,
            rclcpp::ParameterEventHandler *parameter_event_handler,
            const rclcpp::Parameter &parameter,
            const std::string &display_name,
            ParameterGuiFlags flags) override;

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
        std::string m_display_name;
        ParameterGuiFlags m_flags;
    };
}

#include "sfg_rerun_bridge_gui/parameter_gui.tpp"