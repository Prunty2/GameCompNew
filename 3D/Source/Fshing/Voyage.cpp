#include "Voyage.h"
#include "BoatDynamics.h"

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
// One Sunward order is always accessible on the starter line. Alternating
// destinations let a crossing pay for itself even with a three-fish hold.
constexpr int orders[][2] = {
  {1, 2}, {3, 0}, {4, 1}, {0, 5}, {2, 1}, {0, 4}, {1, 3}, {5, 0}
};
constexpr int orderBonuses[] = {20, 24, 44, 36, 56, 98};
constexpr int crossingPremium = 8; // Shells above the nearer quote.
constexpr double runLoss = 0.07; // Fraction of landing progress lost per second without bracing.
constexpr double braceBonus = 0.28; // Maximum increase in reel speed during the following lull.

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

// The pier and quay include clearance for the bow and transom.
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

// Only take the inward velocity component out of a glancing collision.
void slide(Point& velocity, Point from, Point to) {
  if (from.x != to.x) velocity.x = 0;
  if (from.y != to.y) velocity.y = 0;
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
    fight(input);
  }
}

double Voyage::groundSpeed() const {
  return std::hypot(speed, sway);
}

double Voyage::stoppingDistance() const {
  return BoatDynamics::stoppingDistance(groundSpeed(), gear[2]);
}

void Voyage::stopBoat() {
  speed = sway = rudder = yawRate = throttle = 0;
  boosting = false;
}

Point Voyage::buoyPosition(int index) const {
  const Point anchor = grounds[index].pos;
  const Point offset = buoys[index].offset;
  return {anchor.x + offset.x, anchor.y + offset.y};
}

void Voyage::updateBuoys() {
  for (int i = 0; i < static_cast<int>(buoys.size()); ++i) {
    auto& [offset, velocity] = buoys[i];
    const Point anchor = grounds[i].pos;
    if (distance(boat, anchor) > 10 && std::hypot(offset.x, offset.y) < .001 &&
        std::hypot(velocity.x, velocity.y) < .001) {
      offset = velocity = {};
      continue;
    }
    // Damped restoration to the anchor after the pressure wave passes.
    velocity.x -= (7 * offset.x + 4 * velocity.x) * step;
    velocity.y -= (7 * offset.y + 4 * velocity.y) * step;
    offset.x += velocity.x * step;
    offset.y += velocity.y * step;

    // Sweep the float sideways instead of diverting the eight-metre boat.
    // The 1.5 m half-beam, float radius and small fender margin give 2.25 m.
    // Feather that clearance over the bow and stern so contact is gradual.
    const Point local = rotate({anchor.x + offset.x - boat.x, anchor.y + offset.y - boat.y}, -yaw);
    const double t = std::clamp((std::abs(local.x) - 3.0) / 4.2, 0.0, 1.0);
    const double width = 2.25 * (1 - t * t * (3 - 2 * t));
    if (std::abs(local.y) >= width) continue;
    const Point normal = rotate({0, std::copysign(1.0, local.y)}, yaw);
    const double push = width - std::abs(local.y);
    offset.x += normal.x * push;
    offset.y += normal.y * push;
    const double outward = normal.x * velocity.x + normal.y * velocity.y;
    const double impulse = std::min(2.0, outward + push / step) - outward;
    velocity.x += normal.x * impulse;
    velocity.y += normal.y * impulse;
  }
}

void Voyage::sail(Input input) {
  const double demand = std::clamp(input.forward, -1.0, 1.0);
  const double helm = std::clamp(input.right, -1.0, 1.0);
  boosting = input.boost && demand > 0 && !overheated && !input.reel;
  charge = std::clamp(charge + step * (boosting ? -0.16 : 0.12), 0.0, 1.0);
  if (charge == 0) {
    overheated = true;
  } else if (charge >= 0.30) {
    overheated = false;
  }
  BoatDynamics::integrate(*this, demand, helm, input.reel);
  Point velocity = rotate({speed, sway}, yaw);
  const Point next{boat.x + velocity.x * step, boat.y + velocity.y * step};
  boat = {std::clamp(next.x, -99.0, 99.0), std::clamp(next.y, -89.0, 135.0)};
  bool contact = next.x != boat.x || next.y != boat.y;
  if (contact) slide(velocity, next, boat);
  for (const Port& harbor : ports) {
    const Point from = harbor.local(boat);
    Point clipped = from;
    // Both faces may be hit in the same step at the inside corner.
    const bool pier = collide(clipped, -20.1, -3, -6.6, 6.6);
    const bool quay = collide(clipped, -4.1, 34, -20.1, 20.1);
    if (pier || quay) {
      Point local = rotate(velocity, -harbor.yaw);
      slide(local, from, clipped);
      velocity = rotate(local, harbor.yaw);
      boat = harbor.world(clipped);
      contact = true;
    }
  }
  if (contact) {
    const Point local = rotate(velocity, -yaw);
    speed = std::abs(local.x) < .001 ? 0 : local.x;
    sway = std::abs(local.y) < .001 ? 0 : local.y;
  }
  updateBuoys();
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
    if (distance(boat, buoyPosition(i)) <= castRadius) {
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
    case Action::Dock: return groundSpeed() > slowSpeed ? "Brake to moor" : "Moor and go ashore";
    case Action::Cast:
      if (groundSpeed() > slowSpeed) return "Brake to fish";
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
  if (mode == Mode::Sail && current != Action::None && groundSpeed() > slowSpeed) {
    signal(Cue::Denied, "Hold the brake to slow down");
    return;
  }
  switch (current) {
    case Action::Dock:
      port = nearbyPort();
      boat = ports[port].mooring();
      yaw = ports[port].yaw - 90;
      stopBoat();
      moving = false;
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
      stopBoat();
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
    // Pike wait then dart. Schooling fish follow gentler, offset paths.
    // Phase stays monotone so the turn and the direction of travel agree.
    const double pulse = targetFish.kind == 2 ? 0.21 : 0.08;
    const double stroke = phase + pulse * std::sin(phase * 3.6 + i);
    targetFish.pos.x = (4.18 - 0.12 * (i % 2)) * std::sin(stroke);
    targetFish.pos.y = 1.22 + 1.1 * i + 0.27 * std::sin(phase * 1.71) + 0.11 * std::sin(stroke * 2.4 + i);
    targetFish.facingRight = std::cos(stroke) > 0;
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
      hookOffset = {hook.x - fish[i].pos.x, hook.y - fish[i].pos.y};
      fightTime = 0;
      tension = progress = 0;
      phaseIndex = 0;
      pullSide = fish[i].pos.x < 0 ? -1 : 1;
      beginPhase();
      signal(Cue::Bite);
      return;
    }
  }
}

void Voyage::beginPhase() {
  const int kind = fish[hooked].kind;
  const Behavior& gait = profiles[kind];
  running = phaseIndex % 2 == 0;
  if (running) {
    pullSide = -pullSide;
    control = 0;
  }
  // Durations vary by cast, species and run, but never by render frame rate.
  const int beat = (tide + kind + hooked * 2 + phaseIndex * 3) % 7 - 3;
  phaseDuration = (running ? gait.runLength : gait.lull) * (1.0 + 0.04 * beat);
  phaseLeft = phaseDuration;
}

void Voyage::fight(Input input) {
  fishTime += step;
  fightTime += step;
  swim();
  Fish& catchFish = fish[hooked];
  const int kind = catchFish.kind;
  const Behavior& behavior = profiles[kind];
  // Apply the input to the phase the player saw. Giving line is sufficient
  // to land every species. Bracing against a run rewards active rod control.
  if (input.reel && running) {
    tension += step * behavior.strain / (1 + 0.12 * gear[0] + 0.125 * gear[1]);
  } else if (!input.reel) {
    tension -= step * 1.15;
  }
  tension = std::clamp(tension, 0.0, 1.0);
  if (!running && input.reel) {
    progress += step * behavior.reelRate * (1 + 0.17 * gear[1]) * (1 + braceBonus * control);
  } else if (running && !input.reel) {
    const double brace = std::clamp(-pullSide * input.right, 0.0, 1.0);
    control = std::min(1.0, control + step * brace / phaseDuration);
    progress = std::max(0.0, progress - step * runLoss * (1 - brace));
  }

  const double reachLeft = 1 - std::min(progress, 1.0);
  const double side = pullSide * reachLeft * (running ? 3.8 - 0.95 * control : 0.5);
  const double depth = 0.55 + reachLeft * ((running ? 3.55 : 2.55) + 0.26 * std::sin(fightTime * 5.0));
  const double dx = side - catchFish.pos.x;
  catchFish.pos.x += std::clamp(dx * 4.0, -7.0, 7.0) * step;
  catchFish.pos.y += (depth - catchFish.pos.y) * step * 4.0;
  if (std::abs(dx) > 0.05) catchFish.facingRight = dx > 0;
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
    phaseLeft -= step;
    if (phaseLeft <= 0) {
      ++phaseIndex;
      beginPhase();
      signal(running ? Cue::Run : Cue::Calm);
    }
    return;
  }
  mode = Mode::Sail;
  hooked = -1;
}

int Voyage::count() const {
  return std::accumulate(cargo.begin(), cargo.end(), 0);
}

Order Voyage::order(int harbor) const {
  if (harbor < 0 || harbor >= 2) return {-1, 0, 0};
  const int kind = orders[(day - 1) % std::size(orders)][harbor];
  return {kind, 2, orderBonuses[kind]};
}

int Voyage::quote(int harbor, int kind) const {
  if (harbor < 0 || harbor >= 2 || kind < 0 || kind >= 6) return 0;
  // Opposed demand cycles keep each town useful without rerolling on load.
  const int phase = (day + kind * 3 + 7) % 10;
  const int bias = (phase < 5 ? 2 * phase - 5 : 15 - 2 * phase) * (harbor == 0 ? 2 : -2);
  return (baseQuotes[kind] * (100 + bias) + 50) / 100;
}

int Voyage::payout(int harbor, int kind) const {
  if (harbor < 0 || harbor >= 2 || kind < 0 || kind >= 6) return 0;
  const Order request = order(harbor);
  const int lots = request.kind == kind ? cargo[kind] / request.quantity : 0;
  return cargo[kind] * quote(harbor, kind) + lots * request.bonus;
}

int Voyage::value(int harbor) const {
  int sum = 0;
  for (int i = 0; i < 6; ++i) sum += payout(harbor, i);
  return sum;
}

int Voyage::price(int upgrade) const {
  if (upgrade < 0 || upgrade >= 4 || gear[upgrade] >= 2) return 0;
  return prices[upgrade][gear[upgrade]];
}

void Voyage::trade() {
  const int amount = selection == 0 ? value(port) : payout(port, selection - 1);
  if (amount == 0) {
    signal(Cue::Denied, "No matching catch in the hold");
    return;
  }
  const int quantity = selection == 0 ? count() : cargo[selection - 1];
  const Order request = order(port);
  const bool fulfilled = (selection == 0 || selection == 1 + request.kind) && cargo[request.kind] >= request.quantity;
  if (selection == 0) cargo.fill(0);
  else cargo[selection - 1] = 0;
  gold = std::min(limit, gold + amount);
  sold = std::min(limit, sold + quantity);
  ++revision;
  signal(Cue::Sale, fulfilled ? "Order filled - bonus included" : "Catch sold");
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

namespace {

struct Goal {
  const char* caption;
  Point marker;
};

// Use one plan for both the written instruction and the marker. A trip to
// another port begins at the gangway, even when the skipper is at the rig.
Goal nextGoal(const Voyage& v) {
  const bool afloat = v.mode != Mode::Walk && v.mode != Mode::Gear && v.mode != Mode::Market;
  const Point board = ports[v.port].world(gangway);
  auto ashore = [&](const char* caption, int harbor, Point station) -> Goal {
    if (afloat) return {caption, ports[harbor].mooring()};
    return {caption, harbor == v.port ? ports[harbor].world(station) : board};
  };
  auto fishing = [&](const char* caption, int site) -> Goal {
    return {caption, afloat ? v.buoyPosition(site) : board};
  };
  if (v.rig == 2) return ashore("Return the tuna tag to the oil rig", 2, winchPanel);

  const int closest = nearest(v.boat);
  const int other = 1 - closest;
  const int cost = v.price(0);
  const bool saving = v.gold < cost;
  const int here = v.value(closest);
  const int away = v.value(other);
  // A long crossing should either buy the next upgrade or be worth a
  // material premium. A small difference should not hijack the first trip.
  const bool fundsUpgrade = saving && v.gold + here < cost && v.gold + away >= cost;
  const int buyer = fundsUpgrade || away >= here + crossingPremium ? other : closest;
  const Order local = v.order(closest);
  const Order distant = v.order(other);
  const bool full = v.count() == v.capacity();
  const bool filled = v.cargo[local.kind] >= local.quantity || v.cargo[distant.kind] >= distant.quantity;
  if (full || (saving && v.gold + std::max(here, away) >= cost) || (v.rig == 3 && filled)) {
    return ashore(buyer == 0 ? "Sell your haul at Brindle" : "Sell your haul at Gloam", buyer, market);
  }
  if (cost && !saving) {
    return ashore(v.gear[0] == 0 ? "Buy line I at Gear" : "Buy line II at Gear", closest, outfitter);
  }
  if (v.gear[0] == 0) return fishing("Catch a fish at Sunward Shoal", 0);
  if (v.gear[0] == 2 && v.rig == 0) return ashore("Power the winch on the oil rig", 2, winchPanel);
  if (v.rig == 1) return fishing("Catch a tuna at Rig Deep", 3);

  // Guide the midgame toward newly reachable schools. After handing in
  // the tag, keep an order in progress ahead of a fresh one across the bay.
  constexpr const char* requests[][2] = {
    {"Catch 2 Bluegill for Brindle", "Catch 2 Bluegill for Gloam"},
    {"Catch 2 Perch for Brindle", "Catch 2 Perch for Gloam"},
    {"Catch 2 Pike for Brindle", "Catch 2 Pike for Gloam"},
    {"Catch 2 Snapper for Brindle", "Catch 2 Snapper for Gloam"},
    {"Catch 2 Kingfish for Brindle", "Catch 2 Kingfish for Gloam"},
    {"Catch 2 Tuna for Brindle", "Catch 2 Tuna for Gloam"}
  };
  constexpr const char* remaining[] = {
    "Catch one more Bluegill", "Catch one more Perch", "Catch one more Pike",
    "Catch one more Snapper", "Catch one more Kingfish", "Catch one more Tuna"
  };
  // Keep the course stable when crossing the midpoint of the Sound. The
  // western and eastern ports take turns unless the crew has half a lot.
  int town = v.port == 2 ? v.day % 2 : 1 - v.port;
  if (v.cargo[distant.kind] != v.cargo[local.kind]) {
    town = v.cargo[distant.kind] > v.cargo[local.kind] ? other : closest;
  }
  if (v.gear[0] == 1) {
    town = local.kind >= 2 ? closest : other;
    if (v.order(town).kind == 5) {
      const bool west = distance(v.boat, grounds[1].pos) < distance(v.boat, grounds[2].pos);
      return west ? fishing("Fish for Pike at Mosswater", 1) : fishing("Fish for Kingfish at Gloam", 2);
    }
  }
  const int kind = v.order(town).kind;
  int site = -1;
  for (int i = 0; i < 4; ++i) {
    if (grounds[i].line > v.gear[0] || (grounds[i].shallow != kind && grounds[i].deep != kind)) continue;
    if (site < 0 || distance(v.boat, grounds[i].pos) < distance(v.boat, grounds[site].pos)) site = i;
  }
  if (site < 0) return fishing("Fish at Sunward Shoal", 0);
  return fishing(v.cargo[kind] == 1 ? remaining[kind] : requests[kind][town], site);
}

} // namespace

const char* Voyage::objective() const {
  if (mode == Mode::Fight) {
    if (running) return pullSide > 0 ? "Release + lean A" : "Release + lean D";
    if (phaseLeft <= 0.32) return "Run coming";
    return control > 0.5 ? "Hold to reel faster" : "Hold to reel";
  }
  if (mode == Mode::Dive) {
    if (ground == 3 && rig == 1) return "Find the tuna down deep";
    if (!sold && !count()) return "Steer the hook onto a fish";
    constexpr const char* schools[] = {"Bluegill above, Perch below", "Perch above, Pike below",
                                       "Snapper above, Kingfish below", "Kingfish above, Tuna below"};
    return schools[ground];
  }
  if (mode == Mode::Market) return "Sell your catch";
  if (mode == Mode::Gear) return "Upgrade your boat";
  return nextGoal(*this).caption;
}

Point Voyage::target() const {
  return nextGoal(*this).marker;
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
