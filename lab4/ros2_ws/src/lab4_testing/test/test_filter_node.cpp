#include "lab4_testing/filter_node.hpp"
#include <gtest/gtest.h>
#include <chrono>
#include <functional>
#include <optional>
#include <thread>
#include <unistd.h>

using namespace std::chrono_literals;
using Array = std_msgs::msg::Float64MultiArray;

class FilterNodeTest : public ::testing::Test
{
protected:
  void SetUp() override
  {
    rclcpp::init(0, nullptr);
    static unsigned serial = 0;
    const std::string ns = "/lab4_filter_" + std::to_string(getpid()) + "_" +
      std::to_string(++serial);
    auto options = rclcpp::NodeOptions().arguments({"--ros-args", "-r", "__ns:=" + ns});
    filter_ = std::make_shared<lab4_testing::FilterNode>(options);
    probe_ = std::make_shared<rclcpp::Node>("test_probe", options);
    input_ = probe_->create_publisher<Array>("raw_data", 10);
    output_ = probe_->create_subscription<Array>("filtered_data", 10,
      [this](Array::ConstSharedPtr msg) {received_ = *msg;});
    executor_ = std::make_unique<rclcpp::executors::SingleThreadedExecutor>();
    executor_->add_node(filter_);
    executor_->add_node(probe_);
  }

  void TearDown() override
  {
    executor_.reset();
    output_.reset();
    input_.reset();
    probe_.reset();
    filter_.reset();
    rclcpp::shutdown();
  }

  bool wait_for(const std::function<bool()> & ready)
  {
    const auto deadline = std::chrono::steady_clock::now() + 5s;
    while (std::chrono::steady_clock::now() < deadline) {
      executor_->spin_some();
      if (ready()) {return true;}
      std::this_thread::sleep_for(5ms);
    }
    return false;
  }

  bool send(const std::vector<double> & values)
  {
    if (!wait_for([this]() {
        return input_->get_subscription_count() > 0 && output_->get_publisher_count() > 0;
      })) {return false;}
    received_.reset();
    Array msg;
    msg.data = values;
    input_->publish(msg);
    return wait_for([this]() {return received_.has_value();});
  }

  std::shared_ptr<lab4_testing::FilterNode> filter_;
  rclcpp::Node::SharedPtr probe_;
  rclcpp::Publisher<Array>::SharedPtr input_;
  rclcpp::Subscription<Array>::SharedPtr output_;
  std::unique_ptr<rclcpp::executors::SingleThreadedExecutor> executor_;
  std::optional<Array> received_;
};

TEST_F(FilterNodeTest, PublishesExpectedFilteredArray)
{
  ASSERT_TRUE(send({0.0, 4.0, 4.0, 4.0}));
  ASSERT_EQ(received_->data.size(), 4U);
  const std::vector<double> expected{0.0, 1.0, 1.75, 2.3125};
  for (std::size_t i = 0; i < expected.size(); ++i) {
    EXPECT_NEAR(received_->data[i], expected[i], 1e-12);
  }
}

TEST_F(FilterNodeTest, PublishesMultipleIndependentArrays)
{
  ASSERT_TRUE(send({0.0, 4.0, 4.0}));
  ASSERT_TRUE(send({8.0, 8.0}));
  EXPECT_EQ(received_->data, (std::vector<double>{8.0, 8.0}));
}
