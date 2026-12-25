// clang++ -std=c++20 -Wall -Wextra -Werror Unreal/{Source/Fshing/Voyage,Tests/voyage_test}.cpp -o /tmp/voyage && /tmp/voyage
#include "VoyageReplay.h"

#include <algorithm>
#include <cassert>
#include <climits>
#include <cmath>
#include <cstdio>

using namespace Fshing;

namespace {

void hold(Voyage& v, int ticks, Input input) {
  while (ticks-- > 0) v.update(step, input);
}

double distanceFrom(Point a, Point b) {
  return std::hypot(a.x - b.x, a.y - b.y);
}

void walkTo(Voyage& v, Point local) {
  assert(v.mode == Mode::Walk);
  for (int i = 0; i < 1200; ++i) {
    if (distanceFrom(v.walker, local) < 0.1) return;
    const bool cross = local.x < 0 ? std::abs(v.walker.y) > 0.05 : std::abs(v.walker.x - local.x) < 0.05;
    v.update(step, {.forward = cross ? 0 : std::copysign(1.0, local.x - v.walker.x),
                    .right = cross ? std::copysign(1.0, local.y - v.walker.y) : 0, .boost = true});
  }
  assert(false && "Failed to walk across the pier");
}

void board(Voyage& v) {
  walkTo(v, {-15, 0});
  assert(v.action() == Action::Board);
  v.interact();
  assert(v.mode == Mode::Sail);
}

void fullVoyage() {
  Voyage v;
  VoyageReplay pilot;
  int sales = 0;
  int breaks = 0;
  int deliveries = 0;
  while (!pilot.done && !pilot.failed) {
    const unsigned prior = v.cueId;
    const int balance = v.gold;
    const int haul = v.value(v.port);
    pilot.tick(v);
    if (v.cueId == prior) continue;
    if (v.cue == Cue::Escape) {
      ++breaks;
      assert(v.rig == 1 && v.count() == 0);
    } else if (v.cue == Cue::Sale) {
      ++sales;
      assert(v.gold == balance + haul);
    } else if (v.cue == Cue::Complete) {
      ++deliveries;
      assert(v.gold == balance + 150 && v.cargo[5] == 1);
      Voyage duplicate = v;
      duplicate.interact();
      assert(duplicate.gold == v.gold);
    }
  }
  if (pilot.failed) std::fprintf(stderr, "Route blocked at %s\n", pilot.stage());
  assert(pilot.done && !pilot.failed && sales == 2 && breaks == 1 && deliveries == 1);
  assert(v.cargo[3] == 1 && v.rig == 3 && v.gear[0] == 2 && v.sold == 3);
  Voyage restored;
  restored.load(v.save());
  assert(restored.save() == v.save() && restored.mode == Mode::Sail);
  std::printf("Completed deck, trade, rig and postgame route in %.2fs\n", v.time + (v.day - 1) * dayLength);
}

void barriers() {
  Voyage v;
  v.interact();
  assert(v.mode == Mode::Walk);
  hold(v, 850, {.forward = 1});
  assert(v.walker.x == 13);
  hold(v, 100, {.right = 1});
  assert(v.walker.y <= 0.6);
  walkTo(v, {-15, 0});
  hold(v, 120, {.right = 1});
  assert(v.walker.y < 2);
  walkTo(v, {6, 5});
  hold(v, 300, {.forward = -1});
  assert(v.walker.x >= 0);
  board(v);
  hold(v, 600, {.forward = -1});
  assert(v.boat.x >= -85 && v.speed == 0);
  hold(v, 80, {.forward = 1});
  v.interact();
  assert(v.mode == Mode::Sail && v.cue == Cue::Denied);
  double closest = 100;
  for (int i = 0; i < 1200; ++i) {
    v.update(step, {.forward = 1, .boost = true});
    closest = std::min(closest, distanceFrom(v.boat, grounds[0].pos));
  }
  assert(closest > 4.7 && closest < castRadius && v.boat.x > 0);
  assert(!v.boosting || v.charge < 0.3);
  hold(v, 1500, {.forward = 1});
  assert(v.boat.x < 85 && v.charge == 1);
  v.interact();
  assert(v.mode == Mode::Walk && v.port == 1);
}

void commerce() {
  Voyage v;
  v.cargo[0] = 2;
  v.cargo[1] = 1;
  v.interact();
  walkTo(v, {6, -5});
  v.interact();
  v.select(-1);
  assert(v.selection == 6);
  v.interact();
  assert(v.cue == Cue::Denied && v.gold == 0);
  v.select(2);
  const int total = 2 * v.quote(0, 0);
  const int today = v.quote(1, 1);
  assert(v.quote(0, 1) != today);
  v.interact();
  assert(v.gold == total && v.count() == 1 && v.cargo[1] == 1);
  hold(v, 120 * 211, {});
  assert(v.day == 1 && v.quote(1, 1) == today);
  assert(v.back());
  hold(v, 120 * 210, {});
  assert(v.day == 2 && v.quote(1, 1) != today);
  walkTo(v, {6, 5});
  v.interact();
  v.select(-1);
  assert(v.selection == 3);
  v.interact();
  assert(v.capacity() == 5 && v.gold == total - 38);
  v.interact();
  assert(v.cue == Cue::Denied && v.capacity() == 5);
}

void gatesAndRecovery() {
  Voyage v;
  v.boat = grounds[1].pos;
  v.interact();
  assert(v.cue == Cue::Denied && v.mode == Mode::Sail);
  v.gear[0] = 2;
  v.boat = grounds[3].pos;
  v.interact();
  assert(v.cue == Cue::Denied && v.mode == Mode::Sail);
  v.rig = 1;
  v.cargo[0] = v.capacity();
  v.interact();
  assert(v.cue == Cue::Denied && v.mode == Mode::Sail);
  v.cargo[0] = 0;
  v.interact();
  assert(v.mode == Mode::Dive && v.back() && !v.back());
  v.interact();
  hold(v, 90, {.forward = -1, .right = 0.9});
  assert(v.mode == Mode::Fight && v.back() && v.hooked == -1 && v.count() == 0);
  v.boat = ports[2].mooring();
  v.interact();
  hold(v, 800, {.forward = 1});
  assert(v.action() == Action::Winch && v.walker.x <= 5.18);
  Save data{};
  data.fill(INT_MAX);
  v.load(data);
  assert(v.save() == Voyage{}.save());
  data[0] = 1;
  data[1] = INT_MIN;
  data[2] = INT_MIN;
  data[6] = -1;
  v.load(data);
  assert(v.gold == 0 && v.day == 1 && v.rig == 0 && v.count() == 7 && v.capacity() == 7);
  assert(v.time < dayLength && v.sold == 9999999 && v.price(1) == 0);
}

void midnightCast() {
  Voyage v;
  v.time = dayLength - step;
  v.boat = grounds[0].pos;
  v.interact();
  const auto previous = v.fish;
  v.update(step, {});
  assert(v.day == 2 && v.mode == Mode::Dive);
  for (int i = 0; i < 4; ++i) {
    assert(distanceFrom(previous[i].pos, v.fish[i].pos) < 0.04);
  }
}

void replay() {
  Voyage a;
  Voyage b;
  const Input helm{.forward = 1, .right = 0.37, .boost = true};
  for (int i = 0; i < 180; ++i) a.update(1.0 / 30, helm);
  for (int i = 0; i < 864; ++i) b.update(1.0 / 144, helm);
  assert(a.boat.x == b.boat.x && a.boat.y == b.boat.y && a.charge == b.charge);
  const Point p = ports[2].local(ports[2].world({6, 1}));
  assert(distanceFrom(p, {6, 1}) < 1e-10);
}

} // namespace

int main() {
  fullVoyage();
  barriers();
  commerce();
  gatesAndRecovery();
  midnightCast();
  replay();
  std::puts("All voyage checks passed");
}
