#include "lab4_testing/battery_monitor.hpp"

class ConsoleHardwareLogger : public lab4_testing::HardwareLogger
{
public:
  void logCriticalFault(const std::string & reason, float voltage) override
  {
    RCLCPP_ERROR(rclcpp::get_logger("hardware_logger"), "%s: %.2f V", reason.c_str(), voltage);
  }
  void setStatusLed(int color) override
  {
    RCLCPP_INFO(rclcpp::get_logger("hardware_logger"), "LED=%s",
      color == lab4_testing::GREEN ? "GREEN" : "RED");
  }
};

int main(int argc, char ** argv)
{
  rclcpp::init(argc, argv);
  auto hardware = std::make_shared<ConsoleHardwareLogger>();
  rclcpp::spin(std::make_shared<lab4_testing::BatteryMonitor>(hardware));
  rclcpp::shutdown();
  return 0;
}
