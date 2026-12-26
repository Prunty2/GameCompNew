#pragma once

#include <cmath>

namespace Fshing {
struct Wave {
  double kx, ky, amplitude, phase;
};

// Directional modes in radians per metre, metres, radians. Art/materials.py
// reads this table when baking the matching GPU displacement and normals.
inline constexpr Wave spectrum[] = {
  {0.397, 0.166, 0.129, 1.24},
  {0.204, 0.622, 0.073, 4.63},
  {0.865, -0.338, 0.055, 2.18},
  {-0.413, 1.091, 0.035, 5.71},
  {1.443, 0.862, 0.027, 0.39},
  {2.301, -0.185, 0.018, 3.54},
  {1.753, 2.043, 0.012, 1.87},
  {-1.389, 3.287, 0.009, 4.25},
};

inline double swell(double x, double y, double t) {
  double height = 0;
  for (const Wave& w : spectrum) {
    const double omega = std::sqrt(9.81 * std::hypot(w.kx, w.ky));
    height += w.amplitude * std::sin(w.kx*x + w.ky*y - omega*t + w.phase);
  }
  return height;
}
} // namespace Fshing
