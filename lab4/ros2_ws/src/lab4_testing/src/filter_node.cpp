// Обробка raw_data та публікація filtered_data.
#include "lab4_testing/filter_node.hpp"

namespace lab4_testing
{
FilterNode::FilterNode(const rclcpp::NodeOptions & options)
: Node("low_pass_filter", options), filter_(declare_parameter<double>("alpha", 0.25))
{
  publisher_ = create_publisher<std_msgs::msg::Float64MultiArray>("filtered_data", 10);
  subscription_ = create_subscription<std_msgs::msg::Float64MultiArray>(
    "raw_data", 10, [this](std_msgs::msg::Float64MultiArray::ConstSharedPtr input) {
      std_msgs::msg::Float64MultiArray output;
      output.layout = input->layout;
      output.data = filter_.apply(input->data);
      publisher_->publish(output);
      RCLCPP_INFO(get_logger(), "Filtered %zu samples", output.data.size());
    });
  RCLCPP_INFO(get_logger(), "Ready: raw_data -> filtered_data; alpha=%.2f",
    get_parameter("alpha").as_double());
}
}  // namespace lab4_testing
