// Модель руху суглоба та П-регулятор.
#ifndef LAB3_CONTROL__JOINT_SIM_HPP_
#define LAB3_CONTROL__JOINT_SIM_HPP_

#include <algorithm>
#include <cmath>
#include <deque>
#include <stdexcept>

namespace lab3_control
{

struct JointState
{
  double t{0.0};
  double x{0.0};  // рад
  double v{0.0};  // рад/с
};

class DelayedJointPlant
{
public:
  DelayedJointPlant(
    double a_max = 0.5, double actuation_delay = 0.0, double feedback_delay = 0.0,
    double dt = 0.001)
  : a_max_(a_max), actuation_delay_(actuation_delay), feedback_delay_(feedback_delay), dt_(dt)
  {
    if (!std::isfinite(a_max_) || a_max_ <= 0.0 || !std::isfinite(dt_) || dt_ <= 0.0 ||
      !std::isfinite(actuation_delay_) || actuation_delay_ < 0.0 ||
      !std::isfinite(feedback_delay_) || feedback_delay_ < 0.0)
    {
      throw std::invalid_argument("Invalid plant limits, delays or integration step");
    }
    reset();
  }

  void reset(double x0 = 0.0, double v0 = 0.0)
  {
    state_ = JointState{0.0, x0, v0};
    u_applied_ = 0.0;
    commands_.clear();
    history_.clear();
    history_.push_back(state_);
  }

  void command(double t, double u)
  {
    commands_.push_back({t + actuation_delay_, u});
  }

  void advance_to(double t_end)
  {
    constexpr double eps = 1e-9;
    while (state_.t < t_end - eps) {
      while (!commands_.empty() && commands_.front().first <= state_.t + eps) {
        u_applied_ = commands_.front().second;
        commands_.pop_front();
      }
      double step = std::min(dt_, t_end - state_.t);
      if (!commands_.empty()) {
        step = std::min(step, commands_.front().first - state_.t);
      }
      const double dv = std::clamp(u_applied_ - state_.v, -a_max_ * step, a_max_ * step);
      state_.v += dv;
      state_.x += state_.v * step;
      state_.t += step;
      history_.push_back(state_);
    }

    while (history_.size() > 2 && history_[1].t < state_.t - feedback_delay_ - 1.0) {
      history_.pop_front();
    }
  }

  JointState measure(double t) const
  {
    constexpr double eps = 1e-9;
    const double t_meas = t - feedback_delay_;
    JointState result = history_.front();
    for (const auto & s : history_) {
      if (s.t <= t_meas + eps) {
        result = s;
      } else {
        break;
      }
    }
    return result;
  }

  const JointState & true_state() const {return state_;}
  double applied_command() const {return u_applied_;}

private:
  double a_max_;
  double actuation_delay_;
  double feedback_delay_;
  double dt_;
  JointState state_;
  double u_applied_{0.0};
  std::deque<std::pair<double, double>> commands_;  // час застосування, команда
  std::deque<JointState> history_;
};

struct PController
{
  double kp{5.0};
  double target{0.05};
  bool compensate{false};
  double loop_delay{0.0};  // с

  double predict(double x_meas, double v_meas) const
  {
    return compensate ? x_meas + v_meas * loop_delay : x_meas;
  }

  double compute(double x_meas, double v_meas) const
  {
    return kp * (target - predict(x_meas, v_meas));
  }
};

}  // namespace lab3_control

#endif  // LAB3_CONTROL__JOINT_SIM_HPP_
