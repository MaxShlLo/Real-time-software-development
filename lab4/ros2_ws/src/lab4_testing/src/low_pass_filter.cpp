// Фільтр низьких частот.
#include "lab4_testing/low_pass_filter.hpp"

#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <stdexcept>

namespace lab4_testing
{
LowPassFilter::LowPassFilter(double alpha) : alpha_(alpha)
{
  if (!std::isfinite(alpha) || alpha <= 0.0 || alpha > 1.0) {
    throw std::invalid_argument("alpha must be finite and in (0, 1]");
  }
}

std::vector<double> LowPassFilter::apply(const std::vector<double> & input) const
{

  if (input.empty()) {
    std::fputs("EMPTY_INPUT\n", stderr);
    std::abort();
  }
  for (double x : input) {
    if (!std::isfinite(x)) {
      std::fputs("NON_FINITE_INPUT\n", stderr);
      std::abort();
    }
  }
  std::vector<double> output;
  output.reserve(input.size());
  double y = input.front();
  for (double x : input) {
    y = alpha_ * x + (1.0 - alpha_) * y;
    output.push_back(y);
  }
  return output;
}
}  // namespace lab4_testing
