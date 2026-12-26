#pragma once

#include <array>
#include <iterator>

namespace Fshing {

// World and deck coordinates are in metres. Yaw is in degrees from +X toward +Y.
struct Point {
  double x = 0;
  double y = 0;
};

struct Port {
  const char* name;
  Point origin;
  double yaw;
  Point world(Point local) const;
  Point local(Point worldPoint) const;
  Point mooring() const { return world({-19, 0}); }
};

struct Ground {
  const char* name;
  Point pos;
  int line;
  int shallow;
  int deep;
};

inline constexpr Port ports[] = {
  {"Brindle Harbor", {-105, 0}, 180}, {"Gloam Ferry", {105, 5}, 0}, {"Oil Rig", {20, 115}, 90}
};
inline constexpr Ground grounds[] = {
  {"Sunward Shoal", {-56, 0}, 0, 0, 1}, {"Mosswater Pool", {0, -38}, 1, 1, 2},
  {"Outer Gloam", {60, 30}, 1, 3, 4}, {"Rig Deep", {20, 70}, 2, 4, 5}
};
inline constexpr const char* species[] = {"Bluegill", "Perch", "Pike", "Snapper", "Kingfish", "Tuna"};
inline constexpr const char* upgrades[] = {"Line", "Reel", "Engine", "Hold"};
inline constexpr double dayLength = 210;
inline constexpr double step = 1.0 / 120;
inline constexpr double dockRadius = 10;
inline constexpr double castRadius = 10;
inline constexpr double slowSpeed = 3.5;

enum class Mode { Sail, Walk, Market, Gear, Dive, Fight };
enum class Action { None, Dock, Cast, Board, Trade, Equip, Winch, Sell, Buy };
enum class Cue { None, Dock, Cast, Bite, Run, Calm, Land, Escape, Sale, Upgrade, Winch, Complete, Denied };

struct Input {
  double forward = 0;
  double right = 0;
  bool boost = false;
  bool reel = false; // Also brakes at sea.
};

// Horizontal offset [-5,5] and depth [0,5.5] in metres on the underwater camera plane.
struct Fish {
  int kind = 0;
  Point pos;
  bool facingRight = false;
};

// A town pays the bonus for every complete lot in the same sale.
struct Order {
  int kind;
  int quantity;
  int bonus;
};

using Save = std::array<int, 16>;

struct Voyage {
  Mode mode = Mode::Sail;
  Point boat{-81, 0};
  double yaw = 0;
  double speed = 0;   // Forward velocity, m/s. Negative when going astern.
  double sway = 0;    // Starboard velocity, m/s.
  double yawRate = 0; // Degrees per second toward starboard.
  double rudder = 0;  // Signed fraction of full lock.
  double throttle = 0; // Signed fraction of propeller thrust.
  double charge = 1;
  bool boosting = false;
  double groundSpeed() const;
  double stoppingDistance() const; // Metres under full braking, straight ahead.
  Point buoyPosition(int index) const; // Deflected position of the tethered float.
  int port = 0; // Current port on foot.
  Point walker{-15, 0}; // Deck-local.
  double walkYaw = 0;   // Deck-local.
  bool moving = false;
  int ground = 0; // Current ground during fishing.
  Point hook;
  std::array<Fish, 4> fish{};
  int hooked = -1; // Index into fish during Fight.
  bool running = false;
  int pullSide = 0; // Fish direction during a run. Steer opposite to keep the line short.
  double phaseLeft = 0; // Seconds until the next run or lull.
  double tension = 0;  // 0 to 1. A full bar breaks the line.
  double progress = 0; // 0 to 1. A full bar lands the fish.

  int day = 1;
  double time = 0; // Seconds into day.
  int gold = 0;
  int sold = 0;
  int rig = 0; // 0 offline, 1 active, 2 trophy ready, 3 completed.
  std::array<int, 6> cargo{};
  std::array<int, 4> gear{};
  int selection = 0; // Market 0 sells all, 1..6 sell a species. Gear 0..3.
  const char* notice = ""; // Visible while noticeTime > 0.
  double noticeTime = 0;
  Cue cue = Cue::None;
  unsigned cueId = 0; // Increments with each new cue.
  unsigned revision = 0; // Increments on persistent changes.

  void update(double seconds, Input input);
  void interact();
  void select(int delta);
  bool back(); // False in Sail or Walk. Pause there.
  Action action() const;
  const char* prompt() const;
  const char* objective() const;
  Point target() const; // World-space guidance for Sail and Walk.
  int nearbyPort() const;   // -1 outside docking radius.
  int nearbyGround() const; // -1 outside casting radius.
  Order order(int harbor) const;
  int quote(int harbor, int kind) const;
  int payout(int harbor, int kind) const; // Whole stack including complete order lots.
  int value(int harbor) const;
  int count() const;
  int capacity() const { return 3 + gear[3] * 2; }
  int price(int upgrade) const; // 0 means max tier.
  Save save() const;
  void load(const Save& data);

private:
  struct Mooring {
    Point offset;
    Point velocity;
  };
  std::array<Mooring, std::size(grounds)> buoys{};
  void updateBuoys();
  void stopBoat();
  double remainder = 0;
  bool overheated = false;
  int tide = 0;
  double fishTime = 0;
  double fightTime = 0;
  int phaseIndex = 0;
  double phaseDuration = 0;
  double control = 0;
  Point hookOffset;
  void tick(Input input);
  void sail(Input input);
  void walk(Input input);
  void dive(Input input);
  void beginPhase();
  void fight(Input input);
  void trade();
  void buy();
  void winch();
  void signal(Cue sound, const char* text = "");
  void swim();
};

} // namespace Fshing
