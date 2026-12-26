#pragma once

#include "Voyage.h"

#include <algorithm>
#include <cmath>

namespace Fshing::BoatDynamics {

// A planar, body-frame model. Resistances are accelerations per unit mass.
// Thrust at full command balances the hull drag at the advertised top speed.
inline double drag(double velocity) {
  const double resistance = velocity < 0 ? .037 : .015;
  return velocity * (.31 + resistance * std::abs(velocity));
}

inline double approach(double value, double target, double rate) {
  return value + std::clamp(target - value, -rate * step, rate * step);
}

// Emergency reverse thrust and water resistance, in m/s². The closed-form
// integral of v / (a + b v²) gives the helm a conservative stopping distance.
inline constexpr double brakeDrag = .035;
inline double brakeThrust(int engine) { return 4.65 + .35 * engine; }

inline double stoppingDistance(double speed, int engine) {
  return std::log1p(brakeDrag * speed * speed / brakeThrust(engine)) / (2 * brakeDrag);
}

inline void integrate(Voyage& hull, double demand, double helm, bool brake) {
  const int engine = hull.gear[2];
  hull.rudder = approach(hull.rudder, helm, helm == 0 ? 5.0 : 3.5);
  if (brake) {
    hull.throttle = 0;
    hull.speed = approach(hull.speed, 0, brakeThrust(engine) + brakeDrag * hull.speed * hull.speed);
  } else {
    const bool windingDown = hull.throttle * demand < 0 || std::abs(demand) < std::abs(hull.throttle);
    hull.throttle = approach(hull.throttle, demand, windingDown ? 5.0 : 3.0);
    const double cruise = (11.0 + engine * 2.5) * (hull.boosting ? 1.35 : 1.0);
    const double thrust = std::abs(hull.throttle) * drag(hull.throttle < 0 ? -5.0 : cruise);
    hull.speed += (thrust - drag(hull.speed)) * step;
    if (hull.throttle == 0 && std::abs(hull.speed) < .04) hull.speed = 0;
  }

  // The rudder needs flow. Prop wash supplies steering authority while
  // pulling away, and steering reverses as the hull makes sternway.
  const double wash = 1.9 * hull.throttle * std::max(0.0, 1 - std::abs(hull.speed) / 4);
  const double flow = hull.speed + wash;
  const double target = hull.rudder * 11.5 * flow / (1 + .185 * std::abs(flow));
  hull.yawRate += (target - hull.yawRate) * (brake ? 6 : 4) * step;
  if (target == 0 && std::abs(hull.yawRate) < .02) hull.yawRate = 0;
  const double turn = hull.yawRate * step;
  hull.yaw = std::remainder(hull.yaw + turn, 360.0);

  // Preserve world momentum as the hull turns under it. The keel then
  // resists lateral slip, bleeding speed in hard turns without a speed cap.
  const double angle = turn * .017453292519943295;
  const double c = std::cos(angle), s = std::sin(angle);
  const double forward = hull.speed * c + hull.sway * s;
  hull.sway = hull.sway * c - hull.speed * s;
  hull.speed = forward;
  hull.sway -= hull.sway * (2.5 + .11 * std::abs(forward) + .7 * std::abs(hull.sway)) * step;
  if (std::abs(hull.sway) < .001) hull.sway = 0;
}

} // namespace Fshing::BoatDynamics
