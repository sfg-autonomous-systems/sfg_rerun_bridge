#include "sfg_rerun_bridge_core/message_visualizer_plugin.hpp"

#include <regex>

#include "sfg_rerun_bridge_core/constants.hpp"
#include "sfg_utils/cpp_utils.hpp"

#define STRINGIFY(x) #x

namespace sfg_rerun_bridge_core
{
    template <typename Derived, typename... MsgTypes>
    const std::unordered_map<rclcpp::QosPolicyKind, typename MessageVisualizerPlugin<Derived, MsgTypes...>::QoSOverrideOptions> MessageVisualizerPlugin<Derived, MsgTypes...>::s_qos_override_options = {
        {rclcpp::QosPolicyKind::Reliability,
         {rcl_interfaces::msg::ParameterDescriptor()
              .set__description("The reliability policy to use for the subscription.")
              .set__additional_constraints("plugin_name:=sfg_rerun_bridge_gui_plugins::DropdownParameterValueGui dropdown_values:=[system_default,reliable,best_effort]"),
          [](const TopicInfo &topic_info)
          {
              return rclcpp::ParameterValue(sfg_utils::cpp_utils::enum_value_to_snake_case_string(topic_info.m_reliability));
          }}},
        {rclcpp::QosPolicyKind::Durability,
         {rcl_interfaces::msg::ParameterDescriptor()
              .set__description("The durability policy to use for the subscription.")
              .set__additional_constraints("plugin_name:=sfg_rerun_bridge_gui_plugins::DropdownParameterValueGui dropdown_values:=[system_default,transient_local,volatile]"),
          [](const TopicInfo &topic_info)
          {
              return rclcpp::ParameterValue(sfg_utils::cpp_utils::enum_value_to_snake_case_string(topic_info.m_durability));
          }}},
        {rclcpp::QosPolicyKind::History,
         {rcl_interfaces::msg::ParameterDescriptor()
              .set__description("The history policy to use for the subscription.")
              .set__additional_constraints("plugin_name:=sfg_rerun_bridge_gui_plugins::DropdownParameterValueGui dropdown_values:=[system_default,keep_last,keep_all]"),
          [](const TopicInfo &topic_info)
          {
              return rclcpp::ParameterValue(sfg_utils::cpp_utils::enum_value_to_snake_case_string(topic_info.m_history));
          }}},
        {rclcpp::QosPolicyKind::Depth,
         {rcl_interfaces::msg::ParameterDescriptor()
              .set__description("The depth of the subscription's message queue.")
              .set__integer_range({rcl_interfaces::msg::IntegerRange().set__from_value(0).set__to_value(20)}),
          [](const TopicInfo &topic_info)
          {
              return rclcpp::ParameterValue(topic_info.m_history_size);
          }}},
    };

    template <typename Derived, typename... MsgTypes>
    MessageVisualizerPlugin<Derived, MsgTypes...>::MessageVisualizerPlugin() : m_qos{((void)sizeof(MsgTypes), rclcpp::SystemDefaultsQoS{})...} {}

    template <typename Derived, typename... MsgTypes>
    void MessageVisualizerPlugin<Derived, MsgTypes...>::initialize_internal()
    {
        static_assert(
            std::is_same_v<decltype(Derived::s_topic_infos), const std::array<TopicInfo, sizeof...(MsgTypes)>>,
            STRINGIFY(Derived::s_topic_infos) " must be of type 'const std::array<TopicInfo, N>' where N is the number of message types.");

        if constexpr (sizeof...(MsgTypes) > s_max_supported_msg_types)
        {
            throw std::invalid_argument("A maximum of " + std::to_string(s_max_supported_msg_types) + " message types is supported.");
        }

        for (const auto &topic_info : Derived::s_topic_infos)
        {
            if (!std::regex_match(topic_info.m_parameter_name, std::regex(constants::topic_parameter_name_regex)))
            {
                throw std::invalid_argument("Topic parameter name '" + topic_info.m_parameter_name + "' is invalid. It has to match the regex '" + constants::topic_parameter_name_regex + "'.");
            }
        }

        // Declare and retrieve ROS parameters.
        declare_parameters(std::index_sequence_for<MsgTypes...>{});

        initialize_subscribers(std::index_sequence_for<MsgTypes...>{});

        if constexpr (!s_is_single_message)
        {
            m_storage.m_synchronizer = std::apply(
                [&](auto &...subscribers)
                {
                    // Make the queue size configurable via a global parameter.
                    return std::make_unique<typename MultiSubscriberStorage::Synchronizer>(
                        typename MultiSubscriberStorage::SyncPolicy(
                            m_context.m_node->get_parameter(constants::sync_policy_queue_size_parameter_name).as_int()),
                        subscribers...);
                },
                m_storage.m_subscribers);
            register_callback(std::index_sequence_for<MsgTypes...>{});
        }
    }

    template <typename Derived, typename... MsgTypes>
    template <size_t... Indices>
    void MessageVisualizerPlugin<Derived, MsgTypes...>::declare_parameters(std::index_sequence<Indices...>)
    {
        (
            [&]
            {
                const auto &topic_info = Derived::s_topic_infos[Indices];
                const auto topic_parameter_sub_namespace = constants::topic_parameters_sub_namespace + ("." + topic_info.m_parameter_name);
                const auto topic_parameter_name = topic_parameter_sub_namespace + constants::topic_name_parameter_name_suffix;
                const auto msg_type = std::string(rosidl_generator_traits::name<typename std::tuple_element<Indices, MsgTypesTuple>::type>());
                const auto topic_name = declare_parameter(
                                            topic_parameter_name,
                                            "",
                                            rcl_interfaces::msg::ParameterDescriptor()
                                                .set__description("The name of the topic to subscribe to. An empty string disables the subscriber.")
                                                .set__additional_constraints("plugin_name:=sfg_rerun_bridge_gui_plugins::TopicNameParameterValueGui msg_type:=" + msg_type),
                                            [this](const rclcpp::Parameter &parameter)
                                            {
                                                {
                                                    std::lock_guard lock(m_message_mutex);
                                                    m_topic_names[Indices] = parameter.as_string();
                                                }
                                                initialize_subscriber<Indices>();
                                            })
                                            .template as_string();
                {
                    std::lock_guard lock(m_message_mutex);
                    m_topic_names[Indices] = topic_name;
                }

                for (const auto &[policy, qos_override_options] : s_qos_override_options)
                {
                    const auto parameter_name = topic_parameter_sub_namespace + constants::topic_qos_parameters_sub_namespace + "." + rclcpp::qos_policy_kind_to_cstr(policy);
                    auto parameter_value = declare_parameter(
                                               parameter_name,
                                               qos_override_options.m_get_default_value(Derived::s_topic_infos[Indices]),
                                               qos_override_options.m_parameter_descriptor,
                                               [this, policy](const rclcpp::Parameter &parameter)
                                               {
                                                   {
                                                       std::lock_guard lock(m_message_mutex);
                                                       rclcpp::detail::apply_qos_override(policy, parameter.get_parameter_value(), m_qos[Indices]);
                                                   }
                                                   initialize_subscriber<Indices>();
                                               })
                                               .get_parameter_value();

                    std::lock_guard lock(m_message_mutex);
                    rclcpp::detail::apply_qos_override(
                        policy,
                        parameter_value,
                        m_qos[Indices]);
                }
            }(),
            ...);
    }

    // We use std::index_sequence to unpack the parameter packs for both the subscribers
    // tuple and the placeholders tuple. This allows us to programmatically bind
    // the synchronizer's callback to our class method for a variable number of topics.
    template <typename Derived, typename... MsgTypes>
    template <size_t... Indices>
    void MessageVisualizerPlugin<Derived, MsgTypes...>::initialize_subscribers(std::index_sequence<Indices...>)
    {
        (initialize_subscriber<Indices>(), ...);
    }

    template <typename Derived, typename... MsgTypes>
    template <size_t Index>
    void MessageVisualizerPlugin<Derived, MsgTypes...>::initialize_subscriber()
    {
        std::lock_guard lock(m_message_mutex);
        const auto &topic_name = m_topic_names[Index];
        const auto &qos = m_qos[Index];

        if (topic_name == "")
        {
            return;
        }

        try
        {
            if constexpr (s_is_single_message)
            {
                std::get<Index>(m_storage.m_subscribers) = m_context.m_node->template create_subscription<typename SingleSubscriberStorage::MsgType>(
                    topic_name,
                    qos,
                    [this](const typename SingleSubscriberStorage::MsgType::ConstSharedPtr &msg)
                    {
                        invoke_callback(std::forward<decltype(msg)>(msg));
                    },
                    *m_context.m_subscription_options);
            }
            else
            {
                std::get<Index>(m_storage.m_subscribers).subscribe(m_context.m_node, topic_name, qos.get_rmw_qos_profile(), *m_context.m_subscription_options);
            }
        }
        catch (const std::exception &exception)
        {
            RCLCPP_ERROR(
                m_context.m_node->get_logger(),
                "Visualizer '%s' of type '%s' threw an exception while subscribing to topic '%s': %s",
                m_identifier.c_str(),
                m_plugin_name.c_str(),
                topic_name.c_str(),
                exception.what());
        }
    }

    // Normally you could just use a lambda to register the callback and save yourself
    // the hassle of this template function mess, e.g.
    //
    // m_synchronizer->registerCallback(
    //     [this](const typename MsgTypes::ConstSharedPtr &...msgs)
    //     {
    //         callback(msgs...);
    //     });
    //
    // However, this does not work in ROS2 Humble because message_filters::Synchronizer internally
    // always adds a callback with 9 parameters regardless of how many message parameters are actually used:
    //
    // - https://github.com/ros2/message_filters/blob/humble/include/message_filters/signal9.h#L169-L281
    //
    // This results in a compilation error due to the lambda
    // not being callable with the wrong number of arguments.
    //
    // On the flip side, std::bind works because it accepts an arbitrary number
    // of parameters and simply ignores the excess ones. Hence, this shit...
    template <typename Derived, typename... MsgTypes>
    template <size_t... Indices>
    void MessageVisualizerPlugin<Derived, MsgTypes...>::register_callback(std::index_sequence<Indices...>)
    {
        constexpr auto placeholders = std::make_tuple(
            std::placeholders::_1, std::placeholders::_2, std::placeholders::_3,
            std::placeholders::_4, std::placeholders::_5, std::placeholders::_6,
            std::placeholders::_7, std::placeholders::_8, std::placeholders::_9);

        auto function = [this](const typename MsgTypes::ConstSharedPtr &...msgs)
        {
            invoke_callback(std::forward<decltype(msgs)>(msgs)...);
        };

        m_storage.m_synchronizer->registerCallback(std::bind(function, std::get<Indices>(placeholders)...));
    }

    template <typename Derived, typename... MsgTypes>
    template <typename... Args>
    void MessageVisualizerPlugin<Derived, MsgTypes...>::invoke_callback(Args &&...args)
    {
        try
        {
            // We use CRTP to call the derived class's callback instead of a virtual function
            // because this way we save the overhead of a vtable lookup on every message.
            static_cast<Derived *>(this)->callback(std::forward<decltype(args)>(args)...);
        }
        catch (const std::exception &exception)
        {
            RCLCPP_ERROR_THROTTLE(
                m_context.m_node->get_logger(),
                *(m_context.m_node->get_clock()),
                1000,
                "Visualizer '%s' of type '%s' threw an exception while invoking callback: %s",
                m_identifier.c_str(),
                m_plugin_name.c_str(),
                exception.what());
        }
    }
}

#undef STRINGIFY