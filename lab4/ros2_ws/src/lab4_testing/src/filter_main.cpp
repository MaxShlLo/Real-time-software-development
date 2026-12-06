#include "lab4_testing/filter_node.hpp"

int main(int argc, char ** argv)
{
  rclcpp::init(argc, argv);
  rclcpp::spin(std::make_shared<lab4_testing::FilterNode>());
  rclcpp::shutdown();
  return 0;
}
