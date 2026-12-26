#pragma once

#include "Survey.h"
#include "Voyage.h"

namespace Fshing {

// Camera offsets in centimetres relative to the boat at sea level.
struct SailingCamera {
  double back, height, ahead, targetHeight, horizontalFov;
};

// Sample towards the eye in metres. Allow a metre before a bluff and
// ease in the overhead view as the surveyed ground rises above sea level.
inline double cliffPressure(Point boat, Point ahead) {
  double pressure = 0;
  for (double d = 6; d < 13; d += .5) {
    const double elevation = -surveyDepth(boat.x - d*ahead.x, boat.y - d*ahead.y);
    pressure = std::max(pressure, (12.8 - d) / 6.8 * std::clamp(elevation / 3., 0., 1.));
  }
  return pressure;
}

inline SailingCamera sailingCamera(double pull, double proximity, double rigView, double cliff) {
  // Finish the approach before folding the camera over the boat.
  const double approach = std::min(1., cliff * 5);
  proximity = std::lerp(proximity, 1., approach);
  rigView *= 1 - approach;
  const double back = std::lerp(1410. + pull, 1180., proximity);
  const double height = 726 + .48*pull + 150*proximity - 172*rigView;
  const double ahead = std::lerp(290., 100., proximity);
  return {std::lerp(back, 500., cliff), std::lerp(height, 1050., cliff),
          std::lerp(ahead, -65., cliff), std::lerp(121 + 238*rigView, 121., cliff),
          std::lerp(74 + 14*rigView, 86., cliff)};
}

}
