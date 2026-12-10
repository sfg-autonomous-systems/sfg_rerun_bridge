#pragma once

#include "sfg_rerun_bridge_gui/parameter_value_gui_base.hpp"

namespace sfg_rerun_bridge_gui
{
    template <typename ValueType>
    class ParameterValueGui : public ParameterValueGuiBase
    {
    public:
        ParameterValueGui();
        ParameterValueGui(const ParameterValueGui &) = delete;
        ParameterValueGui &operator=(const ParameterValueGui &) = delete;
        ParameterValueGui(ParameterValueGui &&) = delete;
        ParameterValueGui &operator=(ParameterValueGui &&) = delete;
        virtual ~ParameterValueGui() override;

    protected:
        enum class RenderValueAction
        {
            NoOp,
            ResetDisplayValue,
            ApplyDisplayValue
        };

        virtual void initialize(const std::unordered_map<std::string, rclcpp::ParameterValue> &additional_constraints);
        virtual RenderValueAction render_value() = 0;

        rclcpp::Node *m_node;
        ValueType m_display_value;

    private:
        void initialize_internal(
            rclcpp::Node *node,
            rclcpp::ParameterEventHandler *parameter_event_handler,
            const rclcpp::Parameter &parameter,
            const std::unordered_map<std::string, rclcpp::ParameterValue> &additional_constraints,
            ParameterValueGuiFlags flags) override;
        void render_internal() override;
        void parameter_changed_callback(const rclcpp::Parameter &parameter);

        rclcpp::ParameterEventHandler *m_parameter_event_handler;
        rclcpp::ParameterCallbackHandle::SharedPtr m_parameter_callback_handle;
        rclcpp::Parameter m_parameter;
        ParameterValueGuiFlags m_flags;
        std::mutex m_mutex;
    };
}

#include "sfg_rerun_bridge_gui/parameter_value_gui.tpp"
