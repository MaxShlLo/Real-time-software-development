#pragma once

#include "lab4_testing/low_pass_filter.hpp"
#include <rclcpp/rclcpp.hpp>
#include <std_msgs/msg/float64_multi_array.hpp>

namespace lab4_testing
{
class FilterNode : public rclcpp::Node
{
public:
  explicit FilterNode(const rclcpp::NodeOptions & options = rclcpp::NodeOptions());

private:
  LowPassFilter filter_;
  rclcpp::Publisher<std_msgs::msg::Float64MultiArray>::SharedPtr publisher_;
  rclcpp::Subscription<std_msgs::msg::Float64MultiArray>::SharedPtr subscription_;
};
}  // namespace lab4_testing
