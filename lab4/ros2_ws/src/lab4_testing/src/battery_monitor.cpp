// Контроль напруги та втрати даних.
#include "lab4_testing/battery_monitor.hpp"

#include <chrono>
#include <cmath>
#include <stdexcept>
#include <utility>

namespace lab4_testing
{
BatteryMonitor::BatteryMonitor(
  std::shared_ptr<HardwareLogger> hardware, const rclcpp::NodeOptions & options)
: Node("battery_monitor", options), hardware_(std::move(hardware)),
  low_voltage_(declare_parameter<double>("low_voltage", 10.5)),
  timeout_ticks_(declare_parameter<int>("timeout_ticks", 3))
{
  if (!hardware_ || !std::isfinite(low_voltage_) || low_voltage_ <= 0.0 || timeout_ticks_ < 1) {
    throw std::invalid_argument("Invalid battery monitor configuration");
  }
  emergency_ = create_publisher<std_msgs::msg::Bool>(
    "emergency_stop", rclcpp::QoS(1).reliable().transient_local());
  voltage_sub_ = create_subscription<std_msgs::msg::Float32>(
    "battery_voltage", 10, [this](std_msgs::msg::Float32::ConstSharedPtr msg) {
      on_voltage(msg->data);
    });
  watchdog_ = create_wall_timer(std::chrono::seconds(1), [this]() {on_watchdog();});
  reset_ = create_service<std_srvs::srv::Trigger>(
    "reset_fault", [this](std_srvs::srv::Trigger::Request::SharedPtr,
      std_srvs::srv::Trigger::Response::SharedPtr response) {on_reset(*response);});
}

void BatteryMonitor::publish_stop(bool stop)
{
  std_msgs::msg::Bool msg;
  msg.data = stop;
  emergency_->publish(msg);
}

void BatteryMonitor::enter_fault(const std::string & reason, float voltage)
{

  if (fault_) {return;}
  fault_ = true;
  hardware_->logCriticalFault(reason, voltage);
  hardware_->setStatusLed(RED);
  publish_stop(true);
}

void BatteryMonitor::on_voltage(float voltage)
{
  if (!std::isfinite(voltage)) {
    has_voltage_ = false;
    enter_fault("SENSOR_INVALID", 0.0F);
    return;
  }
  has_voltage_ = true;
  voltage_ = voltage;
  missed_ticks_ = 0;
  if (voltage < low_voltage_) {
    enter_fault("UNDER_VOLTAGE", voltage);
  } else if (!fault_) {
    hardware_->setStatusLed(GREEN);
    publish_stop(false);
  }
}

void BatteryMonitor::on_watchdog()
{
  if (missed_ticks_ < timeout_ticks_) {++missed_ticks_;}
  if (missed_ticks_ >= timeout_ticks_) {
    enter_fault("SENSOR_TIMEOUT", 0.0F);
  }
}

void BatteryMonitor::on_reset(std_srvs::srv::Trigger::Response & response)
{
  if (!has_voltage_ || missed_ticks_ >= timeout_ticks_ || voltage_ < low_voltage_) {
    response.success = false;
    response.message = "Fresh safe voltage required";
    return;
  }
  fault_ = false;
  hardware_->setStatusLed(GREEN);
  publish_stop(false);
  response.success = true;
  response.message = "Fault reset";
}
}  // namespace lab4_testing
