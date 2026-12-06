#pragma once

#include <string>

namespace lab4_testing
{
enum LedColor {GREEN = 1, RED = 2};

class HardwareLogger
{
public:
  virtual ~HardwareLogger() = default;
  virtual void logCriticalFault(const std::string & reason, float voltage) = 0;
  virtual void setStatusLed(int color_code) = 0;
};
}  // namespace lab4_testing
