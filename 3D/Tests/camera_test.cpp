#include "../Source/Fshing/SailingCamera.h"

#include <cassert>
#include <cstdio>
#include <initializer_list>
#include <numbers>

using namespace Fshing;

int main() {
  // At compass bearing 328 degrees the shoreline is ahead of the boat.
  const double yaw = (328 - 90) * std::numbers::pi / 180;
  assert(cliffPressure({-99, -32}, {std::cos(yaw), std::sin(yaw)}) == 0);
  for (double y : {80., 87.}) {
    const double cliff = cliffPressure({99, y}, {-1, 0});
    const auto view = sailingCamera(0, 1, 0, cliff);
    assert(surveyDepth(99 + view.back / 100, y) > 0);
  }
  // MaintainYFOV uses the lens's native 16:9 aspect even at 4:3.
  for (int i = 100; i >= 0; --i) {
    const double proximity = i / 100.;
    for (double pull : {0., 275.}) {
      for (double rig : {0., 1. - proximity}) {
        for (int j = 0; j <= 10; ++j) {
          const auto view = sailingCamera(pull, proximity, rig, j / 10.);
          const double pitch = std::atan2(view.height - view.targetHeight, view.back + view.ahead);
          const double halfHeight = std::tan(view.horizontalFov * std::numbers::pi / 360) * 9 / 16;
          // Enclose the 3.86 m stern and 4.10 m bow during an orbit.
          const double down = std::atan2(view.height, view.back - 410);
          const double bottom = .5 + .5 * std::tan(down - pitch) / halfHeight;
          if (bottom > .95) std::fprintf(stderr, "proximity %.2f, hull bottom %.1f%%\n",
                                        proximity, bottom * 100);
          assert(bottom <= .95);
        }
      }
    }
  }
  std::puts("Sailing camera framing passed");
}
