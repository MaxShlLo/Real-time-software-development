#pragma once

#include "lab4_testing/hardware_logger.hpp"
#include <memory>
#include <rclcpp/rclcpp.hpp>
#include <std_msgs/msg/bool.hpp>
#include <std_msgs/msg/float32.hpp>
#include <std_srvs/srv/trigger.hpp>

namespace lab4_testing
{
class BatteryMonitor : public rclcpp::Node
{
public:
  explicit BatteryMonitor(std::shared_ptr<HardwareLogger> hardware,
    const rclcpp::NodeOptions & options = rclcpp::NodeOptions());

private:
  void on_voltage(float voltage);
  void on_watchdog();
  void on_reset(std_srvs::srv::Trigger::Response & response);
  void enter_fault(const std::string & reason, float voltage);
  void publish_stop(bool stop);

  std::shared_ptr<HardwareLogger> hardware_;
  double low_voltage_;
  int timeout_ticks_;
  int missed_ticks_{0};
  bool has_voltage_{false};
  bool fault_{false};
  float voltage_{0.0F};
  rclcpp::Publisher<std_msgs::msg::Bool>::SharedPtr emergency_;
  rclcpp::Subscription<std_msgs::msg::Float32>::SharedPtr voltage_sub_;
  rclcpp::TimerBase::SharedPtr watchdog_;
  rclcpp::Service<std_srvs::srv::Trigger>::SharedPtr reset_;
};
}  // namespace lab4_testing
