#include "Voyage.h"

#include <algorithm>
#include <cmath>
#include <numeric>

namespace Fshing {
namespace {

constexpr double radians = 0.017453292519943295;
constexpr Point market{6, -5};
constexpr Point outfitter{6, 5};
constexpr Point winchPanel{6, 0};
constexpr Point gangway{-15, 0};
constexpr double reach = 2.6;
constexpr int limit = 9999999;
constexpr int version = 1;
constexpr int reward = 150;
constexpr int prices[][2] = {{22, 84}, {30, 75}, {42, 86}, {38, 65}};
constexpr int baseQuotes[] = {26, 32, 58, 48, 74, 130};

struct Behavior {
  double swimRate;
  double runLength;
  double lull;
  double strain;
  double reelRate;
};

constexpr Behavior profiles[] = {
  {0.44, 0.68, 1.90, 0.40, 0.49}, // Bluegill
  {0.50, 0.82, 1.65, 0.59, 0.44}, // Perch
  {0.55, 1.00, 1.35, 1.10, 0.38}, // Pike
  {0.46, 0.97, 1.64, 1.06, 0.40}, // Snapper
  {0.64, 1.12, 1.40, 1.19, 0.36}, // Kingfish
  {0.71, 1.22, 1.25, 1.42, 0.32}  // Tuna
};

double distance(Point a, Point b) {
  return std::hypot(a.x - b.x, a.y - b.y);
}

Point rotate(Point p, double yaw) {
  const double c = std::cos(yaw * radians);
  const double s = std::sin(yaw * radians);
  return {p.x * c - p.y * s, p.y * c + p.x * s};
}

double approach(double value, double goal, double delta) {
  return value + std::clamp(goal - value, -delta, delta);
}

// Expand the wooden pier and quay by the boat's turning radius. Project the
// centre back to the nearest edge, leaving the helm free to turn at rest.
bool collide(Point& p, double left, double right, double bottom, double top) {
  if (p.x <= left || p.x >= right || p.y <= bottom || p.y >= top) {
    return false;
  }
  const double depth = std::min({p.x - left, right - p.x, p.y - bottom, top - p.y});
  if (depth == p.x - left) {
    p.x = left;
  } else if (depth == right - p.x) {
    p.x = right;
  } else if (depth == p.y - bottom) {
    p.y = bottom;
  } else {
    p.y = top;
  }
  return true;
}

int nearest(Point boat) {
  return distance(boat, ports[0].mooring()) <= distance(boat, ports[1].mooring()) ? 0 : 1;
}

// Ease the hull alongside an anchored buoy. Redirect the approaching component
// of the current step tangentially so a dead-centre heading can still pass.
Point passBuoy(Point boat, Point drift) {
  for (const Ground& shoal : grounds) {
    const double r = distance(boat, shoal.pos);
    if (r >= 8 || r < 1e-6) continue;
    const Point toward{(shoal.pos.x - boat.x) / r, (shoal.pos.y - boat.y) / r};
    const double closing = drift.x * toward.x + drift.y * toward.y;
    if (closing <= 0) continue;
    const double side = drift.y * toward.x - drift.x * toward.y < -1e-10 ? -1.0 : 1.0;
    const double angle = std::min(1.0, (8 - r) / 3.2) * 90 * side;
    const Point around = rotate(toward, angle);
    drift.x += closing * (around.x - toward.x);
    drift.y += closing * (around.y - toward.y);
    break;
  }
  return drift;
}

} // namespace

Point Port::world(Point localPoint) const {
  Point offset = rotate(localPoint, yaw);
  return {origin.x + offset.x, origin.y + offset.y};
}

Point Port::local(Point worldPoint) const {
  return rotate({worldPoint.x - origin.x, worldPoint.y - origin.y}, -yaw);
}

void Voyage::update(double seconds, Input input) {
  if (!std::isfinite(seconds) || seconds <= 0) {
    return;
  }
  // Cap catch-up after a suspended window. A stall must not lose a fight.
  remainder += std::min(seconds, 0.25);
  while (remainder + 1e-12 >= step) {
    tick(input);
    remainder -= step;
  }
}

void Voyage::tick(Input input) {
  noticeTime = std::max(0.0, noticeTime - step);
  if (mode == Mode::Market || mode == Mode::Gear) {
    return; // Honour the displayed quote while the player is at the counter.
  }
  time += step;
  if (time + 1e-9 >= dayLength) {
    time = 0;
    day = day == limit ? 1 : day + 1;
    ++revision;
  }
  if (mode == Mode::Sail) {
    sail(input);
  } else if (mode == Mode::Walk) {
    walk(input);
  } else if (mode == Mode::Dive) {
    dive(input);
  } else if (mode == Mode::Fight) {
    fight(input.reel);
  }
}

void Voyage::sail(Input input) {
  const double throttle = std::clamp(input.forward, -1.0, 1.0);
  const double rudder = std::clamp(input.right, -1.0, 1.0);
  boosting = input.boost && throttle > 0 && !overheated && !input.reel;
  charge = std::clamp(charge + step * (boosting ? -0.16 : 0.12), 0.0, 1.0);
  if (charge == 0) {
    overheated = true;
  } else if (charge >= 0.30) {
    overheated = false;
  }
  const double cruising = 11.0 + gear[2] * 2.5;
  const double desired = throttle * (throttle < 0 ? 5.0 : cruising * (boosting ? 1.35 : 1.0));
  const double thrust = desired * speed < 0 ? 11.0 : (boosting ? 10.5 : 6.8);
  const double drag = 1.3 + 0.45 * std::abs(speed);
  speed = input.reel ? approach(speed, 0, 21 * step)
                     : approach(speed, desired, (throttle == 0 ? drag : thrust) * step);
  yaw = std::remainder(yaw + rudder * step * (114 - 48 * std::min(1.0, std::abs(speed) / cruising)), 360.0);
  const Point drift = passBuoy(boat, rotate({speed * step, 0}, yaw));
  Point next{std::clamp(boat.x + drift.x, -99.0, 99.0), std::clamp(boat.y + drift.y, -89.0, 135.0)};
  if (next.x != boat.x + drift.x || next.y != boat.y + drift.y) {
    speed = 0;
  }
  for (const Port& harbor : ports) {
    Point p = harbor.local(next);
    if (collide(p, -20.1, -3, -6.6, 6.6) || collide(p, -4.1, 34, -20.1, 20.1)) {
      next = harbor.world(p);
      speed = 0;
    }
  }
  boat = next;
}

void Voyage::walk(Input input) {
  const double norm = std::hypot(input.forward, input.right);
  moving = norm > 0.01;
  if (!moving) {
    return;
  }
  const double stride = (input.boost ? 7.0 : 4.6) * step / std::max(1.0, norm);
  const Point previous = walker;
  const bool onPier = std::abs(walker.y) <= 1.95;
  const bool inStreet = port < 2 && std::abs(walker.y) <= 0.6;
  walker.x = std::clamp(walker.x + input.forward * stride, onPier ? -15.5 : 0.5, inStreet ? 13.0 : 6.5);
  const double across = walker.x < 0.5 ? 1.95 : (walker.x > 6.5 ? 0.6 : 10);
  walker.y = std::clamp(walker.y + input.right * stride, -across, across);
  if (port == 2) {
    collide(walker, 5.18, 8.0, -1.8, 1.8);
  }
  moving = distance(previous, walker) > 1e-6;
  walkYaw = std::atan2(input.right, input.forward) / radians;
}

int Voyage::nearbyPort() const {
  for (int i = 0; i < 3; ++i) {
    if (distance(boat, ports[i].mooring()) <= dockRadius) {
      return i;
    }
  }
  return -1;
}

int Voyage::nearbyGround() const {
  for (int i = 0; i < 4; ++i) {
    if (distance(boat, grounds[i].pos) <= castRadius) {
      return i;
    }
  }
  return -1;
}

Action Voyage::action() const {
  if (mode == Mode::Sail) {
    if (nearbyPort() >= 0) {
      return Action::Dock;
    }
    if (nearbyGround() >= 0) {
      return Action::Cast;
    }
  } else if (mode == Mode::Walk) {
    if (distance(walker, gangway) <= reach) {
      return Action::Board;
    }
    if (port == 2) {
      return distance(walker, winchPanel) <= reach ? Action::Winch : Action::None;
    }
    if (distance(walker, market) <= reach) {
      return Action::Trade;
    }
    if (distance(walker, outfitter) <= reach) {
      return Action::Equip;
    }
  } else if (mode == Mode::Market) {
    return Action::Sell;
  } else if (mode == Mode::Gear) {
    return Action::Buy;
  }
  return Action::None;
}

const char* Voyage::prompt() const {
  switch (action()) {
    case Action::Dock: return std::abs(speed) > slowSpeed ? "Brake to moor" : "Moor and go ashore";
    case Action::Cast:
      if (std::abs(speed) > slowSpeed) return "Brake to fish";
      if (count() >= capacity()) return "Hold full - sell at market";
      if (grounds[nearbyGround()].line > gear[0]) return "Upgrade your line at Gear";
      if (nearbyGround() == 3 && rig == 0) return "Power the rig winch first";
      return "Drop line";
    case Action::Board: return "Board boat";
    case Action::Trade: return "Visit fish market";
    case Action::Equip: return "Visit outfitter";
    case Action::Winch:
      if (gear[0] < 2) return "Winch requires line II";
      if (rig == 0) return "Power the winch";
      if (rig == 1) return "Catch a tuna at Rig Deep";
      if (rig == 2) return "Deliver the tuna tag";
      return "Winch online";
    case Action::Sell: return selection == 0 ? "Sell entire hold" : "Sell species";
    case Action::Buy: return "Buy upgrade";
    default: return "";
  }
}

void Voyage::signal(Cue sound, const char* text) {
  cue = sound;
  ++cueId;
  notice = text;
  noticeTime = *text ? 3.0 : 0;
}

void Voyage::interact() {
  const Action current = action();
  if (mode == Mode::Sail && current != Action::None && std::abs(speed) > slowSpeed) {
    signal(Cue::Denied, "Hold the brake to slow down");
    return;
  }
  switch (current) {
    case Action::Dock:
      port = nearbyPort();
      boat = ports[port].mooring();
      yaw = ports[port].yaw - 90;
      speed = 0;
      boosting = moving = false;
      walker = gangway;
      walkYaw = 0;
      mode = Mode::Walk;
      signal(Cue::Dock, ports[port].name);
      break;
    case Action::Board:
      mode = Mode::Sail;
      moving = false;
      yaw = std::remainder(ports[port].yaw + 180, 360.0);
      boat = ports[port].world({-22, 0});
      signal(Cue::Dock);
      break;
    case Action::Cast:
      ground = nearbyGround();
      if (count() >= capacity() || gear[0] < grounds[ground].line || (ground == 3 && rig == 0)) {
        signal(Cue::Denied, prompt());
        return;
      }
      mode = Mode::Dive;
      speed = 0;
      boosting = false;
      fishTime = 0;
      // Capture the tide at cast time so a day change never teleports a fish.
      tide = (day + sold + count() - 1) % 7;
      hook = {0, 0.25};
      swim();
      signal(Cue::Cast);
      break;
    case Action::Trade:
    case Action::Equip:
      moving = false;
      selection = 0;
      mode = current == Action::Trade ? Mode::Market : Mode::Gear;
      noticeTime = 0;
      break;
    case Action::Winch: winch(); break;
    case Action::Sell: trade(); break;
    case Action::Buy: buy(); break;
    default: break;
  }
}

void Voyage::select(int delta) {
  if (mode == Mode::Market || mode == Mode::Gear) {
    const int rows = mode == Mode::Market ? 7 : 4;
    selection = (selection + delta % rows + rows) % rows;
    noticeTime = 0;
  }
}

bool Voyage::back() {
  if (mode == Mode::Market || mode == Mode::Gear) {
    mode = Mode::Walk;
    return true;
  }
  if (mode == Mode::Dive || mode == Mode::Fight) {
    mode = Mode::Sail;
    hooked = -1;
    signal(Cue::Escape, "Line retrieved");
    return true;
  }
  return false;
}

void Voyage::swim() {
  for (int i = 0; i < 4; ++i) {
    if (i == hooked) continue;
    Fish& targetFish = fish[i];
    targetFish.kind = i < 2 ? grounds[ground].shallow : grounds[ground].deep;
    const Behavior& gait = profiles[targetFish.kind];
    const double phase = fishTime * gait.swimRate + i * 2.42 + tide * 0.43;
    targetFish.pos.x = 4.22 * std::sin(phase);
    targetFish.pos.y = 1.22 + 1.1 * i + 0.29 * std::sin(phase * 1.71);
    targetFish.facingRight = std::cos(phase) > 0;
  }
}

void Voyage::dive(Input input) {
  fishTime += step;
  swim();
  const double stride = 3.4 * step / std::max(1.0, std::hypot(input.right, input.forward));
  hook.x = std::clamp(hook.x + input.right * stride, -5.0, 5.0);
  hook.y = std::clamp(hook.y - input.forward * stride, 0.2, 5.5);
  for (int i = 0; i < 4; ++i) {
    if (distance(hook, fish[i].pos) < 0.47) {
      mode = Mode::Fight;
      hooked = i;
      bite = fish[i].pos;
      hookOffset = {hook.x - bite.x, hook.y - bite.y};
      fightTime = 0;
      tension = progress = 0;
      running = true;
      signal(Cue::Bite);
      return;
    }
  }
}

void Voyage::fight(bool reel) {
  fishTime += step;
  fightTime += step;
  swim();
  Fish& catchFish = fish[hooked];
  const int kind = catchFish.kind;
  const Behavior& behavior = profiles[kind];
  const bool runs = std::fmod(fightTime, behavior.runLength + behavior.lull) < behavior.runLength;
  if (running != runs) {
    running = runs;
    signal(running ? Cue::Run : Cue::Calm);
  }
  if (reel && running) {
    tension += step * behavior.strain / (1 + 0.12 * gear[0] + 0.125 * gear[1]);
  } else if (!reel) {
    tension -= step * 1.15;
  }
  tension = std::clamp(tension, 0.0, 1.0);
  if (!running && reel) {
    progress += step * behavior.reelRate * (1 + 0.17 * gear[1]);
  } else if (running && !reel) {
    progress = std::max(0.0, progress - step * 0.055);
  }

  const double pull = std::clamp(fightTime * 1.8, 0.0, 1.0);
  const double surge = running ? 1.0 : 0.35;
  const double turn = std::sin(fightTime * 2.3);
  const double side = 2.9 * turn * (1 - progress);
  const double depth = (0.55 + (1 - progress) * 2.95) + surge * 0.26 * std::sin(fightTime * 5.0);
  catchFish.pos.x = bite.x + pull * (side - bite.x);
  catchFish.pos.y = bite.y + pull * (depth - bite.y);
  catchFish.facingRight = std::cos(fightTime * 2.3) > 0;
  const double slack = std::max(0.0, 1.0 - fightTime / 0.24);
  hook = {catchFish.pos.x + slack * hookOffset.x, catchFish.pos.y + slack * hookOffset.y};
  if (progress >= 1) {
    progress = 1;
    ++cargo[kind];
    if (kind == 5 && rig == 1) rig = 2;
    ++revision;
    signal(Cue::Land, species[kind]);
  } else if (tension >= 1 || fightTime >= 45) {
    signal(Cue::Escape, tension >= 1 ? "Line snapped - release during runs" : "Fish escaped");
  } else {
    return;
  }
  mode = Mode::Sail;
  hooked = -1;
}

int Voyage::count() const {
  return std::accumulate(cargo.begin(), cargo.end(), 0);
}

int Voyage::quote(int harbor, int kind) const {
  if (harbor < 0 || harbor >= 2 || kind < 0 || kind >= 6) return 0;
  // Opposed demand cycles keep each town useful without rerolling on load.
  const int phase = (day + kind * 3 + 7) % 10;
  const int bias = (phase < 5 ? 2 * phase - 5 : 15 - 2 * phase) * (harbor == 0 ? 2 : -2);
  return (baseQuotes[kind] * (100 + bias) + 50) / 100;
}

int Voyage::value(int harbor) const {
  int sum = 0;
  for (int i = 0; i < 6; ++i) sum += cargo[i] * quote(harbor, i);
  return sum;
}

int Voyage::price(int upgrade) const {
  if (upgrade < 0 || upgrade >= 4 || gear[upgrade] >= 2) return 0;
  return prices[upgrade][gear[upgrade]];
}

void Voyage::trade() {
  const int amount = selection == 0 ? value(port) : quote(port, selection - 1) * cargo[selection - 1];
  if (amount == 0) {
    signal(Cue::Denied, "No matching catch in the hold");
    return;
  }
  const int quantity = selection == 0 ? count() : cargo[selection - 1];
  if (selection == 0) cargo.fill(0);
  else cargo[selection - 1] = 0;
  gold = std::min(limit, gold + amount);
  sold = std::min(limit, sold + quantity);
  ++revision;
  signal(Cue::Sale, "Catch sold");
}

void Voyage::buy() {
  const int cost = price(selection);
  if (!cost || cost > gold) {
    signal(Cue::Denied, cost == 0 ? "Already fully upgraded" : "Sell more fish to afford this");
    return;
  }
  gold -= cost;
  ++gear[selection];
  ++revision;
  signal(Cue::Upgrade, "Upgrade fitted");
}

void Voyage::winch() {
  if (gear[0] < 2 || rig == 1 || rig == 3) {
    signal(Cue::Denied, prompt());
    return;
  }
  if (rig == 0) {
    rig = 1;
    signal(Cue::Winch, "Winch online - Rig Deep is open");
  } else {
    rig = 3;
    gold = std::min(limit, gold + reward);
    signal(Cue::Complete, "Tuna tag delivered! +150 shells");
    noticeTime = 7;
  }
  ++revision;
}

const char* Voyage::objective() const {
  if (mode == Mode::Fight) return running ? "Release - let it run" : "Hold to reel";
  if (mode == Mode::Dive) return ground == 3 && rig == 1 ? "Find the tuna down deep" : "Steer the hook onto a fish";
  if (mode == Mode::Market) return "Sell your catch";
  if (mode == Mode::Gear) return "Upgrade your boat";
  if (rig == 2) return "Return the tuna tag to the oil rig";
  if (count() == capacity()) return "Hold full - visit a fish market";
  if (rig == 3) return "Tag delivered - fish the Sound";
  if (gear[0] < 2) {
    if (gold >= price(0)) return gear[0] == 0 ? "Buy line I at Gear" : "Buy line II at Gear";
    if (count() && gold + value(nearest(boat)) >= price(0)) return "Sell your haul at the fish market";
    return gear[0] == 0 ? "Catch a fish at Sunward Shoal" : "Fish Mosswater or Outer Gloam";
  }
  return rig == 0 ? "Power the winch on the oil rig" : "Catch a tuna at Rig Deep";
}

Point Voyage::target() const {
  const int closest = nearest(boat);
  const bool shop = gear[0] < 2 && gold >= price(0);
  const bool sell = count() == capacity() ||
                    (gear[0] < 2 && !shop && count() && gold + value(closest) >= price(0));
  const bool platform = rig == 2 || (rig == 0 && gear[0] == 2 && !sell);
  if (mode == Mode::Walk || mode == Mode::Gear || mode == Mode::Market) {
    if (port == 2 && platform) return ports[port].world(winchPanel);
    if (port < 2 && !platform) {
      if (sell || (rig == 3 && count())) return ports[port].world(market);
      if (shop) return ports[port].world(outfitter);
    }
    return ports[port].world(gangway);
  }
  if (platform) return ports[2].mooring();
  if (sell || shop || (rig == 3 && count())) return ports[closest].mooring();
  if (rig == 1) return grounds[3].pos;
  if (gear[0] == 1) return grounds[boat.x > 25 ? 2 : 1].pos;
  return grounds[0].pos;
}

Save Voyage::save() const {
  Save data{version, gold, day, sold, rig, static_cast<int>(time)};
  std::copy(gear.begin(), gear.end(), data.begin() + 6);
  std::copy(cargo.begin(), cargo.end(), data.begin() + 10);
  return data;
}

void Voyage::load(const Save& data) {
  *this = Voyage{};
  if (data[0] != version) return;
  gold = std::clamp(data[1], 0, limit);
  day = std::clamp(data[2], 1, limit);
  sold = std::clamp(data[3], 0, limit);
  time = std::clamp(data[5], 0, static_cast<int>(dayLength) - 1);
  for (int i = 0; i < 4; ++i) gear[i] = std::clamp(data[6 + i], 0, 2);
  rig = gear[0] == 2 ? std::clamp(data[4], 0, 3) : 0;
  for (int i = 0; i < 6; ++i) cargo[i] = std::clamp(data[10 + i], 0, capacity() - count());
}

} // namespace Fshing
