#pragma once

#include "lab4_testing/hardware_logger.hpp"
#include <gmock/gmock.h>

class MockHardwareLogger : public lab4_testing::HardwareLogger
{
public:
  MOCK_METHOD(void, logCriticalFault, (const std::string & reason, float voltage), (override));
  MOCK_METHOD(void, setStatusLed, (int color_code), (override));
};
