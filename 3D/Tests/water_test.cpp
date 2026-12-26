#include "../Source/Fshing/Swell.h"
#include "../Source/Fshing/WakeField.h"

#include <cassert>
#include <cstdio>

using namespace Fshing;

struct Reading {
  float height = 0;
  double energy = 0;
  float foam = 0;
};

Reading measure(const WakeField& field) {
  Reading result;
  for (int j = 0; j < WakeField::size; ++j) {
    for (int i = 0; i < WakeField::size; ++i) {
      const auto& a = field.at(i,j);
      assert(std::isfinite(a.h) && std::abs(a.h) <= .5 && a.foam >= 0 && a.foam <= 1);
      result.height = std::max(result.height,std::abs(a.h));
      result.energy += a.h*a.h + a.velocity*a.velocity;
      result.foam = std::max(result.foam,a.foam);
    }
  }
  return result;
}

int main() {
  assert(std::abs(swell(1,0,1)-swell(1,0,2)) > .01);
  WakeField f;
  WakeField::Hull p{0,0,0,0,0};
  f.advance(p,.2);
  assert(measure(f).energy == 0);
  p.thrust = 1;
  p.speed = 9;
  for (int i = 1; i <= 120; ++i) {
    p.x = .15*i;
    f.advance(p,1./60);
  }
  auto wash = measure(f);
  assert(wash.height > .13 && wash.foam > .7);
  // At speed, the wake is a pair of propagating crests outside the beam.
  float side = 0;
  for (int j = 185; j < 220; ++j) {
    for (int i = 65; i < 125; ++i) side = std::max(side,std::abs(f.at(i,j).h));
  }
  assert(side > .015);
  assert(f.displacement(-200,0) == 0);
  assert(std::abs(f.displacement(f.x()+2.55,f.y()+.9)) > .02);
  // Holding a heading and then coming about must leave the previous wake
  // behind in world coordinates, independently of the render frame rate.
  WakeField turning = f, slowFrames = f;
  for (int i = 1; i <= 42; ++i) {
    const double angle = i*.022;
    const double radius = 9./(60*.022);
    WakeField::Hull boat{p.x+radius*std::sin(angle),radius*(1-std::cos(angle)),
                         angle*180/3.141592653589793,9.,1.};
    turning.advance(boat,1./60);
    if (i%2 == 0) slowFrames.advance(boat,1./30);
  }
  // This area is no longer behind the new heading.
  for (const auto* track : {&turning,&slowFrames}) {
    const int i = 160+int(std::round((13.5-track->x())/.15));
    const int j = 160-int(std::round(track->y()/.15));
    assert(track->at(i,j).foam > .25);
  }
  assert(std::abs(turning.displacement(19.,2.)-slowFrames.displacement(19.,2.)) < .01);
  p.yaw = 90;
  p.speed = p.thrust = 0;
  f.advance(p,0);
  assert(measure(f).energy == wash.energy);
  f.advance(p,.2);
  const auto remaining = measure(f);
  assert(remaining.foam > .5 && remaining.energy > .1);
  for (int i = 0; i < 40; ++i) f.advance(p,.2);
  auto settled = measure(f);
  assert(settled.energy < wash.energy*.01 && settled.foam < .01);
  p.speed = -5;
  p.thrust = -1;
  for (int i = 0; i < 20; ++i) {
    p.y -= 5./30;
    f.advance(p,1./30);
  }
  assert(measure(f).height > .05);
  p.x += 60;
  f.advance(p,0);
  assert(measure(f).energy == 0);
  WakeField anchored;
  anchored.advance({0.,0.,0.,0.,0.,.75},.2);
  auto moored = measure(anchored);
  assert(moored.height > .001 && moored.height < .06 && moored.foam == 0);
  std::printf("Water passed. Peak %.3f m, outer crest %.3f m, residual energy %.5f%%\n",
    wash.height,side,100*settled.energy/wash.energy);
}
