#include "lab4_testing/battery_monitor.hpp"
#include "mock_hardware_logger.hpp"
#include <gtest/gtest.h>
#include <rcl/timer.h>
#include <limits>

using ::testing::_;
using ::testing::StrictMock;
using lab4_testing::GREEN;
using lab4_testing::RED;
using Bool = std_msgs::msg::Bool;
using Voltage = std_msgs::msg::Float32;
using Reset = std_srvs::srv::Trigger;

class BatteryMonitorTest : public ::testing::Test
{
protected:
  void SetUp() override
  {
    static std::size_t next_domain = 150;
    rclcpp::InitOptions init_options;
    init_options.set_domain_id(next_domain++);
    rclcpp::init(0, nullptr, init_options);
    hardware_ = std::make_shared<StrictMock<MockHardwareLogger>>();
    node_ = std::make_shared<lab4_testing::BatteryMonitor>(hardware_);
    input_ = rtest::findSubscription<Voltage>(node_, "/battery_voltage");
    output_ = rtest::findPublisher<Bool>(node_, "/emergency_stop");
    service_ = rtest::findService<Reset>(node_, "/reset_fault");
    timers_ = rtest::findTimers(node_);
    ASSERT_TRUE(input_);
    ASSERT_TRUE(output_);
    ASSERT_TRUE(service_);
    ASSERT_EQ(timers_.size(), 1U);
  }

  void TearDown() override
  {
    service_.reset();
    timers_.clear();
    input_.reset();
    output_.reset();
    node_.reset();
    hardware_.reset();
    rclcpp::shutdown();
  }

  void voltage(float value)
  {
    Voltage msg;
    msg.data = value;
    input_->handle_message(msg);
  }

  void tick(int count = 1)
  {
    for (int i = 0; i < count; ++i) {timers_[0]->execute_callback(nullptr);}
  }

  void expect_stop(bool value)
  {
    Bool msg;
    msg.data = value;
    EXPECT_CALL(*output_, publish(msg)).Times(1);
  }

  void reset(bool success)
  {
    auto header = std::make_shared<rmw_request_id_t>();
    auto request = std::make_shared<Reset::Request>();
    Reset::Response expected;
    expected.success = success;
    expected.message = success ? "Fault reset" : "Fresh safe voltage required";
    EXPECT_CALL(*service_, send_response(*header, expected)).Times(1);
    service_->handle_request(header, request);
  }

  std::shared_ptr<StrictMock<MockHardwareLogger>> hardware_;
  std::shared_ptr<lab4_testing::BatteryMonitor> node_;
  rclcpp::Subscription<Voltage>::SharedPtr input_;
  std::shared_ptr<rtest::PublisherMock<Bool>> output_;
  std::shared_ptr<rtest::ServiceMock<Reset>> service_;
  std::vector<rclcpp::TimerBase::SharedPtr> timers_;
};

TEST_F(BatteryMonitorTest, NormalVoltageSetsGreenAndPublishesFalse)
{
  EXPECT_CALL(*hardware_, logCriticalFault(_, _)).Times(0);
  EXPECT_CALL(*hardware_, setStatusLed(GREEN)).Times(1);
  expect_stop(false);
  voltage(12.4F);
}

TEST_F(BatteryMonitorTest, UnderVoltageLogsExactlyOnceAndStops)
{
  EXPECT_CALL(*hardware_, logCriticalFault("UNDER_VOLTAGE", 9.8F)).Times(1);
  EXPECT_CALL(*hardware_, setStatusLed(RED)).Times(1);
  expect_stop(true);
  voltage(9.8F);
  voltage(9.8F);
}

TEST_F(BatteryMonitorTest, WatchdogStopsOnThirdMissingTick)
{
  int64_t period_ns = 0;
  ASSERT_EQ(rcl_timer_get_period(timers_[0]->get_timer_handle().get(), &period_ns), RCL_RET_OK);
  EXPECT_EQ(period_ns, 1000000000LL);
  EXPECT_CALL(*hardware_, logCriticalFault(_, _)).Times(0);
  EXPECT_CALL(*hardware_, setStatusLed(_)).Times(0);
  EXPECT_CALL(*output_, publish(_)).Times(0);
  tick(2);
  ::testing::Mock::VerifyAndClearExpectations(hardware_.get());
  ::testing::Mock::VerifyAndClearExpectations(output_.get());
  EXPECT_CALL(*hardware_, logCriticalFault("SENSOR_TIMEOUT", 0.0F)).Times(1);
  EXPECT_CALL(*hardware_, setStatusLed(RED)).Times(1);
  expect_stop(true);
  tick(5);
}

TEST_F(BatteryMonitorTest, ResetFaultSucceedsAfterFreshSafeVoltage)
{
  ::testing::InSequence sequence;
  EXPECT_CALL(*hardware_, logCriticalFault("UNDER_VOLTAGE", 9.8F)).Times(1);
  EXPECT_CALL(*hardware_, setStatusLed(RED)).Times(1);
  expect_stop(true);
  voltage(9.8F);

  voltage(12.0F);
  EXPECT_CALL(*hardware_, setStatusLed(GREEN)).Times(1);
  expect_stop(false);
  reset(true);
}

TEST_F(BatteryMonitorTest, RejectsResetWhileVoltageIsUnsafe)
{
  EXPECT_CALL(*hardware_, logCriticalFault("UNDER_VOLTAGE", 9.8F)).Times(1);
  EXPECT_CALL(*hardware_, setStatusLed(RED)).Times(1);
  EXPECT_CALL(*hardware_, setStatusLed(GREEN)).Times(0);
  expect_stop(true);
  voltage(9.8F);
  reset(false);
}

TEST_F(BatteryMonitorTest, FreshMessageRestartsWatchdogCounter)
{
  EXPECT_CALL(*hardware_, setStatusLed(GREEN)).Times(1);
  expect_stop(false);
  tick(2);
  voltage(12.4F);
  tick(2);
  EXPECT_CALL(*hardware_, logCriticalFault("SENSOR_TIMEOUT", 0.0F)).Times(1);
  EXPECT_CALL(*hardware_, setStatusLed(RED)).Times(1);
  expect_stop(true);
  tick();
}

TEST_F(BatteryMonitorTest, NonFiniteVoltageCausesSensorFault)
{
  EXPECT_CALL(*hardware_, logCriticalFault("SENSOR_INVALID", 0.0F)).Times(1);
  EXPECT_CALL(*hardware_, setStatusLed(RED)).Times(1);
  expect_stop(true);
  voltage(std::numeric_limits<float>::quiet_NaN());
  voltage(std::numeric_limits<float>::infinity());
  reset(false);
}

TEST_F(BatteryMonitorTest, ThresholdVoltageIsSafe)
{
  EXPECT_CALL(*hardware_, logCriticalFault(_, _)).Times(0);
  EXPECT_CALL(*hardware_, setStatusLed(GREEN)).Times(1);
  expect_stop(false);
  voltage(10.5F);
}
