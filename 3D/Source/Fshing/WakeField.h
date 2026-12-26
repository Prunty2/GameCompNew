#pragma once

#include <algorithm>
#include <cmath>
#include <vector>

namespace Fshing {

// A local, world-aligned damped wave equation. The field moves by integral
// cells and retains overlapping samples in world space as the vessel turns.
// Height and velocity are in metres and metres per 60 Hz solver tick.
class WakeField {
public:
  static constexpr int size = 320;
  static constexpr double spacing = .15;
  struct Cell {
    float h = 0, velocity = 0, foam = 0;
  };
  struct Hull {
    double x, y, yaw, speed, thrust;
    double chop = 0;
  };

  double x() const { return centreX * spacing; }
  double y() const { return centreY * spacing; }
  const Cell& at(int i, int j) const { return water[j*size+i]; }

  double displacement(double east, double south) const {
    const double u = (east-x())/spacing+size/2, v = (south-y())/spacing+size/2;
    if (u < 1 || u >= size-2 || v < 1 || v >= size-2) return 0;
    const int i = int(u), j = int(v);
    const double north = std::lerp(at(i,j).h,at(i+1,j).h,u-i);
    const double below = std::lerp(at(i,j+1).h,at(i+1,j+1).h,u-i);
    const double fade = std::clamp((std::min({u,v,size-u,size-v})-2)*.054,0.,1.);
    return std::lerp(north,below,v-j)*fade;
  }

  void advance(const Hull& hull, double seconds) {
    if (!started || std::hypot(hull.x-last.x, hull.y-last.y) > 7) {
      started = true;
      last = hull;
      std::fill(water.begin(), water.end(), Cell{});
      centreX = int(std::round(hull.x/spacing));
      centreY = int(std::round(hull.y/spacing));
      remainder = 0;
    }
    if (seconds <= 0) return;
    remainder += std::min(seconds, .2)*60;
    const int ticks = int(remainder+1e-8);
    if (!ticks) return;
    remainder -= ticks;
    for (int i = 1; i <= ticks; ++i) {
      const double t = double(i)/ticks;
      Hull p{last.x + t*(hull.x-last.x), last.y + t*(hull.y-last.y),
             last.yaw + t*std::remainder(hull.yaw-last.yaw, 360.),
             last.speed + t*(hull.speed-last.speed), hull.thrust, last.chop+t*(hull.chop-last.chop)};
      solve(p);
    }
    last = hull;
  }

private:
  std::vector<Cell> water = std::vector<Cell>(size*size);
  std::vector<Cell> next = std::vector<Cell>(size*size);
  int centreX = 0, centreY = 0;
  double remainder = 0;
  Hull last{};
  bool started = false;
  static float bell(float x) {
    float weight = std::max(0.f, 1.f-x*x);
    return weight*weight;
  }

  void solve(const Hull& p) {
    const int col = int(std::round(p.x/spacing)), row = int(std::round(p.y/spacing));
    const int dx = col-centreX, dy = row-centreY;
    centreX = col;
    centreY = row;
    const int x0 = std::max(1,1-dx), x1 = std::min(size-1,size-1-dx);
    const int y0 = std::max(1,1-dy), y1 = std::min(size-1,size-1-dy);
    if (dx || dy) std::fill(next.begin(), next.end(), Cell{});
    // Courant number 0.39 (3.51 m/s). Absorbing border prevents reflections
    // from the moving edge of the numerical domain.
    for (int j = y0; j < y1; ++j) {
      for (int i = x0; i < x1; ++i) {
        const Cell* a = &water[(j+dy)*size+i+dx];
        const float lap = a[-1].h+a[1].h+a[-size].h+a[size].h-4*a->h;
        const float damping = std::min(1.f,.86f+.01f*std::min({i,j,size-1-i,size-1-j}));
        float v = (.980f*a->velocity+.1521f*lap)*damping;
        float h = std::clamp((a->h+v+.027f*lap)*(.997f*damping),-.48f,.48f);
        // Newly breaking shoulders create bubbles away from the boat.
        // Spread them across neighbours so the wash widens as it ages.
        const float neighbours = a[-1].foam+a[1].foam+a[-size].foam+a[size].foam;
        const float breaking = std::max(0.f,h-.049f)*3.6f + std::max(0.f,-lap-.012f)*2;
        const float air = std::max(a->foam*.718f+neighbours*.068f,breaking);
        next[j*size+i] = {h,v,std::min(air,1.f)*damping};
      }
    }
    water.swap(next);
    const float u = std::min(1.,std::abs(p.speed)/11.);
    const float prop = std::max(u*.64f,float(std::abs(p.thrust)));
    // Even a moored hull reflects a small part of the incoming swell.
    const float reflection = .022f * (1-u) * p.chop;
    if (prop < .001f && std::abs(reflection) < .0001f) return;
    const float c = std::cos(p.yaw*.01745329252), s = std::sin(p.yaw*.01745329252);
    // Part the bow wave along the tapered hull, draw a trough amidships
    // and release displaced water at the transom. Thrust churns the screw
    // independently of forward motion, including while going astern.
    for (int j = -39; j <= 39; ++j) {
      for (int i = -39; i <= 39; ++i) {
        const float wx = x()+i*spacing-p.x, wy = y()+j*spacing-p.y;
        const float along = c*wx+s*wy;
        const float across = std::abs(c*wy-s*wx);
        if (across > 3.5f) continue;
        const float f = p.speed >= 0 ? along : -along;
        const float shoulder = std::max(.22f,1.58f-.46f*std::max(f-1.f,0.f));
        const float bow = bell((f-2.55f)*.54f)*bell((across-shoulder)*1.10f);
        const float trough = bell(f*.37f)*bell((across-1.3f)*1.12f);
        const float stern = bell((f+3.47f)*1.04f)*bell((across-1.17f)*1.31f);
        const float screw = bell((along+4.1f)*.65f)*bell(across*.87f);
        Cell& a = water[(size/2+j)*size+size/2+i];
        const float mix = std::min(1.f, (bow+trough+stern)*u + screw*prop);
        a.h += .58f*(u*(.31f*bow-.145f*trough+.18f*stern)-.093f*prop*screw-mix*a.h);
        a.velocity *= 1-.77f*mix;
        a.h += .29f*(reflection*(bow-stern)-a.h*std::abs(reflection)*20*(bow+stern));
        a.foam = std::max(a.foam,std::min(1.f,u*(1.34f*bow+.78f*stern)+prop*screw*.91f));
      }
    }
  }
};
} // namespace Fshing
