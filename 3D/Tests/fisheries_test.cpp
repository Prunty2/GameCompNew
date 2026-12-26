// Compile this file with Source/Fshing/Voyage.cpp. VoyageReplay covers the
// end-to-end trip. These checks isolate the fish, buyer and guidance rules.
#include "../Source/Fshing/Voyage.h"

#include <algorithm>
#include <array>
#include <cassert>
#include <cmath>
#include <cstdio>
#include <string_view>

using namespace Fshing;

namespace {

bool at(Point a, Point b) {
  return std::hypot(a.x - b.x, a.y - b.y) < 1e-6;
}

void ordersAcrossSeason() {
  std::array<bool, 6> requested{};
  // Eight order combinations intersect a ten-day quote cycle.
  for (int day = 1; day <= 40; ++day) {
    Voyage v;
    v.day = day;
    v.gear[3] = 2;
    assert(v.order(0).kind != v.order(1).kind);
    assert(std::min(v.order(0).kind, v.order(1).kind) < 2);
    for (int port = 0; port < 2; ++port) {
      const Order request = v.order(port);
      const int kind = request.kind;
      requested[kind] = true;
      assert(request.quantity == 2 && request.bonus > 0);
      for (int n = 0; n <= v.capacity(); ++n) {
        v.cargo[kind] = n;
        const int expected = n * v.quote(port, kind) + n / request.quantity * request.bonus;
        assert(v.value(port) == expected && v.payout(port, kind) == expected);
        assert(v.value(1 - port) == n * v.quote(1 - port, kind));
        Voyage copy;
        copy.load(v.save());
        assert(copy.save() == v.save() && copy.value(port) == expected);
        copy.mode = Mode::Market;
        copy.port = port;
        copy.interact();
        assert(copy.gold == expected && copy.sold == n && copy.count() == 0);
        copy.interact();
        assert(copy.gold == expected && copy.cue == Cue::Denied);
      }
      v.cargo[kind] = 0;
    }
  }
  for (const bool seen : requested) assert(seen);
}

void splitDelivery() {
  Voyage v;
  v.gear[3] = 1;
  v.gear[0] = 2;
  v.rig = 3;
  v.cargo[1] = 2;
  v.cargo[2] = 2;
  v.time = dayLength - step;
  assert(v.payout(0, 1) == 84 && v.payout(1, 1) == 68);
  assert(v.payout(0, 2) == 122 && v.payout(1, 2) == 154);
  assert(v.value(2) == 0 && v.payout(0, -1) == 0 && v.payout(1, 6) == 0);
  v.mode = Mode::Market;
  v.select(2);
  v.update(0.2, {});
  assert(v.day == 1);
  v.interact();
  assert(v.gold == 84 && v.sold == 2 && v.count() == 2);
  assert(std::string_view(v.notice).find("bonus") != std::string_view::npos);
  v.back();
  assert(at(v.target(), ports[0].world({-15, 0})));
  v.interact();
  assert(at(v.target(), ports[1].mooring()));
  Voyage restored;
  restored.load(v.save());
  assert(v.value(1) == restored.value(1) && v.sold == restored.sold);
  v.update(step, {});
  assert(v.day == 2 && v.order(1).kind == 0 && v.payout(1, 2) == 2 * v.quote(1, 2));
}

void course() {
  Voyage v;
  assert(at(v.target(), v.buoyPosition(0)));
  v.cargo[0] = 1;
  assert(at(v.target(), ports[0].mooring()));
  v.cargo[0] = 0;
  v.gear[0] = 1;
  assert(at(v.target(), v.buoyPosition(1)));
  assert(std::string_view(v.objective()) == "Catch 2 Pike for Gloam");
  v.cargo[2] = 1;
  assert(at(v.target(), v.buoyPosition(1)));
  assert(std::string_view(v.objective()) == "Catch one more Pike");
  v.cargo[2] = 2;
  assert(at(v.target(), ports[1].mooring()));
  assert(std::string_view(v.objective()) == "Sell your haul at Gloam");
  v.gear[0] = 2;
  assert(at(v.target(), ports[2].mooring()));
  v.rig = 1;
  assert(at(v.target(), v.buoyPosition(3)));
  v.cargo[5] = 1;
  v.rig = 2;
  assert(at(v.target(), ports[2].mooring()));
  v.rig = 3;
  assert(at(v.target(), ports[1].mooring()));

  v.cargo.fill(0);
  for (v.day = 1; v.day <= 8; ++v.day) {
    for (int town = 0; town < 2; ++town) {
      const int wanted = v.order(town).kind;
      v.cargo[wanted] = 1;
      bool reachable = false;
      for (int i = 0; i < 4; ++i) {
        if (!at(v.target(), v.buoyPosition(i))) continue;
        reachable = grounds[i].shallow == wanted || grounds[i].deep == wanted;
      }
      assert(reachable);
      v.cargo[wanted] = 0;
    }
  }
}

Voyage bite(int site, int fish, int tide) {
  Voyage v;
  v.boat = grounds[site].pos;
  v.gear[0] = grounds[site].line;
  v.rig = site == 3 ? 1 : 0;
  v.sold = tide;
  v.interact();
  assert(v.mode == Mode::Dive);
  v.hook = v.fish[fish].pos;
  v.update(step, {});
  assert(v.mode == Mode::Fight && v.hooked == fish);
  return v;
}

int land(Voyage v, bool steer, int reactionTicks) {
  int ticks = 0;
  const int kind = v.fish[v.hooked].kind;
  int delay = 0;
  Input controls;
  while (v.mode == Mode::Fight) {
    assert(v.phaseLeft > 0 && std::abs(v.pullSide) == 1);
    if (v.running) {
      const char key = v.pullSide == 1 ? 'A' : 'D';
      assert(std::string_view(v.objective()).back() == key);
    }
    if (delay == 0) {
      controls.right = steer && v.running ? -v.pullSide : 0;
      controls.reel = !v.running;
    } else {
      --delay;
    }
    const bool run = v.running;
    v.update(step, controls);
    if (v.running != run) delay = reactionTicks;
    ++ticks;
    assert(ticks <= 45 * 120 + 1);
  }
  assert(v.cue == Cue::Land && v.cargo[kind] == 1 && v.count() == 1);
  if (kind == 5) assert(v.rig == 2);
  return ticks;
}

void fights() {
  int passive = 0;
  int active = 0;
  int delayed = 0;
  int samples = 0;
  for (int site = 0; site < 4; ++site) {
    for (int fish = 0; fish < 4; ++fish) {
      for (int tide = 0; tide < 7; ++tide) {
        const Voyage v = bite(site, fish, tide);
        const int unassisted = land(v, false, 0);
        const int braced = land(v, true, 0);
        assert(braced < unassisted);
        passive += unassisted;
        active += braced;
        delayed += land(v, false, 24); // 200 ms reaction delay.
        ++samples;
      }
    }
  }
  std::printf("%d fights, mean %.2fs normal, %.2fs braced, %.2fs at 200 ms reaction\n",
              samples, passive * step / samples, active * step / samples, delayed * step / samples);

  Voyage a = bite(3, 3, 0);
  Voyage b = a;
  for (int i = 0; i < 30; ++i) a.update(1.0 / 30, {});
  for (int i = 0; i < 144; ++i) b.update(1.0 / 144, {});
  assert(a.phaseLeft == b.phaseLeft && a.hook.x == b.hook.x && a.hook.y == b.hook.y);
  while (a.mode == Mode::Fight) a.update(step, {});
  assert(a.cue == Cue::Escape && !a.count() && a.rig == 1);
  assert(b.back() && b.mode == Mode::Sail && !b.count());
}

} // namespace

int main() {
  ordersAcrossSeason();
  splitDelivery();
  course();
  fights();
  std::puts("Fisheries checks passed");
}
