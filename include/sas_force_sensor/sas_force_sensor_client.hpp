#pragma once
/*
# Copyright (c) 2020-2026 Murilo Marques Marinho
#
#    This file is part of sas_force_sensor.
#
#    sas_force_sensor is free software: you can redistribute it and/or modify
#    it under the terms of the GNU Lesser General Public License as published by
#    the Free Software Foundation, either version 3 of the License, or
#    (at your option) any later version.
#
#    sas_force_sensor is distributed in the hope that it will be useful,
#    but WITHOUT ANY WARRANTY; without even the implied warranty of
#    MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
#    GNU Lesser General Public License for more details.
#
#    You should have received a copy of the GNU Lesser General Public License
#    along with sas_force_sensor.  If not, see <https://www.gnu.org/licenses/>.
#
# ################################################################
#
#   Author: Murilo M. Marinho, email: murilomarinho@ieee.org
#
# ################################################################*/

#include <atomic>

#include <dqrobotics/DQ.h>

#include <rclcpp/rclcpp.hpp>
#include <chrono>

#include <geometry_msgs/msg/wrench_stamped.hpp>
#include <std_msgs/msg/empty.hpp>
#include <sas_core/sas_object.hpp>

// NOLINTNEXTLINE(google-build-using-namespace): code that includes this header relies on it.
using namespace DQ_robotics;

namespace sas
{
/**
 * @class ForceSensorClient
 * @brief Client for force/torque sensor readings.
 *
 * ForceSensorClient subscribes to the `geometry_msgs/msg/WrenchStamped` topic
 * published by a `sas::ForceSensorServer` and exposes the latest force and
 * torque readings as dqrobotics `DQ` (pure quaternion) objects.
 */
class ForceSensorClient : private sas::Object
{
private:
    std::shared_ptr<rclcpp::Node> node_;

    std::atomic_bool enabled_;
    const std::string topic_prefix_;

    rclcpp::Subscription<geometry_msgs::msg::WrenchStamped>::SharedPtr subscriber_wrench_;
    rclcpp::Publisher<std_msgs::msg::Empty>::SharedPtr publisher_zero_signal_;
    DQ force_;
    DQ torque_;
    std::atomic<std::chrono::steady_clock::rep> last_reading_ticks_;

    void _callback_wrench(const geometry_msgs::msg::WrenchStamped& msg);

public:
    ForceSensorClient() = delete;
    ForceSensorClient(const ForceSensorClient&) = delete;

    /**
     * @brief Construct a new ForceSensorClient.
     *
     * @param node Shared pointer to the rclcpp::Node used for communication.
     * @param topic_prefix Prefix used to compose the ROS topic name (defaults to "GET_FROM_NODE",
     *                      in which case the node name is used).
     */
    ForceSensorClient(const std::shared_ptr<rclcpp::Node>& node, const std::string& topic_prefix = "GET_FROM_NODE");

    /**
     * @brief Check whether the client has received at least one force/torque reading.
     *
     * @return true if enabled, false otherwise.
     */
    [[nodiscard]] bool is_enabled() const;

    /**
     * @brief Get the last received force reading.
     *
     * @return DQ (pure quaternion) representing the sensed force vector.
     * @throws std::runtime_error if the client is not enabled yet.
     */
    [[nodiscard]] DQ get_force() const;

    /**
     * @brief Get the last received torque reading.
     *
     * @return DQ (pure quaternion) representing the sensed torque vector.
     * @throws std::runtime_error if the client is not enabled yet.
     */
    [[nodiscard]] DQ get_torque() const;

    /**
     * @brief Ask the server to zero (tare) the sensor in hardware.
     *
     * Publishes on `<topic_prefix>/set/zero_signal`. Only servers that called
     * ForceSensorServer::set_zero_callback() act on it. Send it only while the
     * sensor is unloaded (e.g. the tool at rest, clear of contact): the reading
     * at that moment becomes the new zero. The request is not acknowledged;
     * watch the readings to confirm it took effect.
     *
     * @return true if at least one server is subscribed to zero signals (the
     *         request was delivered to it), false otherwise (nothing was sent).
     */
    [[nodiscard]] bool send_zero_signal() const;

    /**
     * @brief Time since the last force/torque reading arrived.
     *
     * Measured on this client's steady clock when the reading is received, so it is
     * independent of the server's clock. A server that stops publishing (e.g. a
     * driver that lost its robot) leaves the last reading cached by get_force() and
     * get_torque(); use this to tell a live sensor from a stale cache.
     *
     * @return Seconds elapsed since the last reading was received.
     * @throws std::runtime_error if the client is not enabled yet.
     */
    [[nodiscard]] double get_time_since_last_reading() const;

    /**
     * @brief Get the configured topic prefix.
     *
     * @return std::string Topic prefix used by this client.
     */
    [[nodiscard]] std::string get_topic_prefix() const;
};

}  // namespace sas
