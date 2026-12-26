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

#include <functional>

#include <dqrobotics/DQ.h>

#include <rclcpp/rclcpp.hpp>
#include <geometry_msgs/msg/wrench_stamped.hpp>
#include <std_msgs/msg/empty.hpp>
#include <sas_core/sas_object.hpp>

// NOLINTNEXTLINE(google-build-using-namespace): code that includes this header relies on it.
using namespace DQ_robotics;

namespace sas
{
/**
 * @class ForceSensorServer
 * @brief Server for force/torque sensor readings.
 *
 * ForceSensorServer publishes force/torque readings, obtained from a physical
 * (or simulated) force sensor, as a `geometry_msgs/msg/WrenchStamped` message.
 * Any number of `sas::ForceSensorClient` instances can subscribe to that topic
 * to retrieve the latest reading.
 *
 * A server whose sensor can be zeroed (tared) in hardware may also accept zero
 * requests from clients: see set_zero_callback().
 */
class ForceSensorServer : private sas::Object
{
private:
    std::shared_ptr<rclcpp::Node> node_;

    const std::string topic_prefix_;

    rclcpp::Publisher<geometry_msgs::msg::WrenchStamped>::SharedPtr publisher_wrench_;
    rclcpp::Subscription<std_msgs::msg::Empty>::SharedPtr subscriber_zero_signal_;
    std::function<void()> zero_callback_;

    void _callback_zero_signal(const std_msgs::msg::Empty& msg);

public:
    ForceSensorServer() = delete;
    ForceSensorServer(const ForceSensorServer&) = delete;

    /**
     * @brief Construct a new ForceSensorServer.
     *
     * @param node Shared pointer to the rclcpp::Node used for communication.
     * @param topic_prefix Prefix used to compose the ROS topic name (defaults to "GET_FROM_NODE",
     *                      in which case the node name is used).
     */
    ForceSensorServer(const std::shared_ptr<rclcpp::Node>& node, const std::string& topic_prefix = "GET_FROM_NODE");

    /**
     * @brief Publish the current force/torque reading.
     *
     * @param force DQ (pure quaternion) representing the sensed force vector.
     * @param torque DQ (pure quaternion) representing the sensed torque vector.
     */
    void send_force_torque(const DQ& force, const DQ& torque) const;

    /**
     * @brief Accept zero (tare) requests from clients.
     *
     * Subscribes to `<topic_prefix>/set/zero_signal` (`std_msgs/msg/Empty`) and
     * calls @p callback once per request, from the thread that spins the node.
     * The callback should zero the sensor in hardware (e.g. the UR e-Series
     * `zero_ftsensor()`); it is the requester's responsibility to send the
     * request only while the sensor is unloaded. Servers that never call this
     * method do not subscribe, so zero requests sent to them are ignored.
     *
     * @param callback Function that zeroes the sensor. Calling this method again
     *                 replaces the previous callback.
     */
    void set_zero_callback(const std::function<void()>& callback);

    /**
     * @brief Get the configured topic prefix.
     *
     * @return std::string Topic prefix used by this server.
     */
    [[nodiscard]] std::string get_topic_prefix() const;
};

}  // namespace sas
