#include "sfg_rerun_bridge/gui_elements/ros_parameters/parameter_factory.hpp"

#include "sfg_rerun_bridge/gui_elements/ros_parameters/bool_parameter.hpp"
#include "sfg_rerun_bridge/gui_elements/ros_parameters/double_parameter.hpp"
#include "sfg_rerun_bridge/gui_elements/ros_parameters/int_parameter.hpp"
#include "sfg_rerun_bridge/gui_elements/ros_parameters/string_parameter.hpp"
#include "sfg_rerun_bridge/gui_elements/ros_parameters/qos_reliability_parameter.hpp"
#include "sfg_rerun_bridge_core/constants.hpp"
#include "sfg_utils/cpp_utils.hpp"

namespace sfg_rerun_bridge::gui_elements::ros_parameters
{
    std::unique_ptr<GuiElement> ParameterFactory::create(
        rclcpp::Node *node,
        rclcpp::ParameterEventHandler *parameter_event_handler,
        const rclcpp::Parameter &parameter,
        const std::string &display_name)
    {
        auto parameter_descriptor = node->describe_parameter(parameter.get_name());

        switch (parameter.get_type())
        {
        case rclcpp::ParameterType::PARAMETER_BOOL:
            return std::make_unique<BoolParameter>(node, parameter_event_handler, parameter, display_name);
        case rclcpp::ParameterType::PARAMETER_INTEGER:
            return std::make_unique<IntParameter>(node, parameter_event_handler, parameter, display_name);
        case rclcpp::ParameterType::PARAMETER_DOUBLE:
            return std::make_unique<DoubleParameter>(node, parameter_event_handler, parameter, display_name);
        case rclcpp::ParameterType::PARAMETER_STRING:
            return std::make_unique<StringParameter>(node, parameter_event_handler, parameter, display_name);
        default:
            break;
        }

        throw std::runtime_error("Unsupported parameter type '" + parameter.get_type_name() + "' for parameter '" + parameter.get_name() + "'.");
    }
}