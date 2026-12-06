#pragma once

#include <vector>

namespace lab4_testing
{
class LowPassFilter
{
public:
  explicit LowPassFilter(double alpha = 0.25);
  std::vector<double> apply(const std::vector<double> & input) const;

private:
  double alpha_;
};
}  // namespace lab4_testing
