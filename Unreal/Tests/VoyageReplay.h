#pragma once

#include "../Source/Fshing/Voyage.h"

#include <algorithm>
#include <cmath>
#include <iterator>

namespace Fshing {

// Test pilot for the standalone checks and development builds. Start with a
// fresh voyage, call tick once per simulation step, disable user save writes.
// Every action goes through the same input surface as a human playthrough.
class VoyageReplay {
  enum class Task { Cast, Catch, Moor, Sell, Buy, Winch, Board };
  struct Leg {
    const char* label;
    Task task;
    int target; // Ground, port, species, expected line or winch state.
  };
  static constexpr Leg route[] = {
    {"Sunward Shoal", Task::Cast, 0},
    {"Land Bluegill", Task::Catch, 0},
    {"Brindle Harbor", Task::Moor, 0},
    {"Brindle market", Task::Sell, 0},
    {"Buy line I", Task::Buy, 1},
    {"Leave Brindle", Task::Board, 0},
    {"Mosswater Pool", Task::Cast, 1},
    {"Land Pike", Task::Catch, 2},
    {"Cast again", Task::Cast, 1},
    {"Fill the hold", Task::Catch, 2},
    {"Gloam Ferry", Task::Moor, 1},
    {"Gloam market", Task::Sell, 0},
    {"Buy line II", Task::Buy, 2},
    {"Leave Gloam", Task::Board, 1},
    {"Oil Rig", Task::Moor, 2},
    {"Power the winch", Task::Winch, 1},
    {"Leave the rig", Task::Board, 2},
    {"Rig Deep", Task::Cast, 3},
    {"Snap line on a run", Task::Catch, -1},
    {"Retry deep cast", Task::Cast, 3},
    {"Tag the tuna", Task::Catch, 5},
    {"Return to oil rig", Task::Moor, 2},
    {"Deliver tag", Task::Winch, 3},
    {"Resume free play", Task::Board, 2},
    {"Outer Gloam", Task::Cast, 2},
    {"Land Snapper", Task::Catch, 3}
  };

  int index = 0;
  int ticks = 0;
  int hold = 0;
  bool lowering = false;

  void advance(bool ok) {
    if (!ok) {
      failed = true;
      return;
    }
    ticks = 0;
    lowering = false;
    done = ++index == static_cast<int>(std::size(route));
  }

  static void steer(Voyage& v, const Leg& leg) {
    const Point goal = leg.task == Task::Moor ? ports[leg.target].mooring() : v.buoyPosition(leg.target);
    const double x = goal.x - v.boat.x;
    const double y = goal.y - v.boat.y;
    const double distance = std::hypot(x, y);
    if (distance < 7.5 && v.groundSpeed() <= .05) {
      v.interact();
      return;
    }
    // Back along a short approach instead of pirouetting at anchor. Let the
    // rudder centre and the yaw rate settle before arriving on the bearing.
    const double bearing = std::atan2(y, x) * 180 / std::acos(-1.0);
    const double angle = std::remainder(bearing - v.yaw, 360.0);
    const bool astern = distance < 40 && std::abs(angle) > 125;
    const double drive = astern ? -1 : 1;
    const double turn = std::remainder(angle - (astern ? 180 : 0), 360.0);
    const double error = drive * (turn - .25 * v.yawRate) - 4 * v.rudder;
    const bool brake = distance <= 6.5 + v.stoppingDistance();
    v.update(step, {.forward = drive, .right = std::abs(error) < 1.5 || brake ? 0 : std::copysign(1., error),
                    .boost = distance > 30 && std::abs(turn) < 10, .reel = brake});
  }

  static bool walk(Voyage& v, Point target) {
    const double dx = target.x - v.walker.x;
    const double dy = target.y - v.walker.y;
    if (std::hypot(dx, dy) < 0.1) return true;
    const bool across = target.x < 0 ? std::abs(dy) > 0.05 : std::abs(dx) < 0.05;
    v.update(step, {.forward = across ? 0 : std::copysign(1.0, dx),
                    .right = across ? std::copysign(1.0, dy) : 0, .boost = true});
    return false;
  }

  void fish(Voyage& v, int kind) {
    if (v.mode == Mode::Dive) {
      const bool deep = kind < 0 || grounds[v.ground].deep == kind;
      // Skirt the top school when targeting trophy fish.
      if (deep && !lowering && v.hook.x < 4.95) {
        v.update(step, {.right = 1});
      } else if (deep && v.hook.y < 4.6) {
        lowering = true;
        v.update(step, {.forward = -1});
      } else {
        const Point aim = v.fish[deep ? 3 : 0].pos;
        v.update(step, {.forward = std::clamp((v.hook.y - aim.y) * 8, -1.0, 1.0),
                        .right = std::clamp((aim.x - v.hook.x) * 8, -1.0, 1.0)});
      }
    } else if (v.mode == Mode::Fight) {
      v.update(step, {.reel = kind <= 0 || !v.running});
      if (v.mode == Mode::Sail) {
        advance(kind < 0 ? v.cue == Cue::Escape && v.rig == 1 : v.cue == Cue::Land && v.cargo[kind] > 0);
        hold = 120;
      }
    } else {
      failed = true;
    }
  }

public:
  bool done = false;
  bool failed = false;

  const char* stage() const { return done ? "Complete" : route[index].label; }

  void tick(Voyage& v) {
    if (done || failed) return;
    if (++ticks > 45 * 120) {
      failed = true;
      return;
    }
    if (hold > 0) {
      --hold;
      v.update(step, {});
      return;
    }
    const Leg& leg = route[index];
    switch (leg.task) {
      case Task::Moor:
      case Task::Cast:
        steer(v, leg);
        if (v.mode == Mode::Sail) break;
        advance(leg.task == Task::Moor ? v.mode == Mode::Walk && v.port == leg.target
                                       : v.mode == Mode::Dive && v.ground == leg.target);
        if (v.mode == Mode::Walk) hold = 120;
        break;
      case Task::Catch:
        fish(v, leg.target);
        break;
      case Task::Buy:
      case Task::Sell: {
        const bool buy = leg.task == Task::Buy;
        if (v.mode == Mode::Walk) {
          if (walk(v, {6, buy ? 5.0 : -5.0})) {
            v.interact();
            hold = 180;
          }
        } else if (v.mode == (buy ? Mode::Gear : Mode::Market)) {
          v.interact();
          v.back();
          advance(buy ? v.cue == Cue::Upgrade && v.gear[0] == leg.target : v.cue == Cue::Sale && v.count() == 0);
          hold = 60;
        } else {
          failed = true;
        }
        break;
      }
      case Task::Winch:
        if (walk(v, {5.1, 0})) {
          v.interact();
          advance(v.rig == leg.target);
          hold = 240;
        }
        break;
      case Task::Board:
        if (walk(v, {-15, 0})) {
          v.interact();
          advance(v.mode == Mode::Sail && v.port == leg.target);
        }
        break;
    }
  }
};

} // namespace Fshing
