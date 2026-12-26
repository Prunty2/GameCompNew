#pragma once

#include "Survey.h"

#include <algorithm>
#include <cmath>

// The printed layer only changes when the basin is rebuilt. The canvas uses
// this same metre grid for pier plans, soundings, boat and course overlays.
namespace SoundChart {

inline constexpr int west = -166, north = -142;
inline constexpr int width = 332, height = 300;
inline constexpr int density = 5; // texture pixels per metre
inline constexpr int columns = width * density, rows = height * density;

struct Colour {
  float r, g, b;
};

inline constexpr Colour bands[] = {
  {192, 226, 201}, {160, 218, 205}, {131, 203, 200}, {111, 188, 195},
  {94, 172, 186}, {78, 156, 178}, {65, 139, 166}, {54, 122, 154}
};

inline Colour mix(Colour a, Colour b, float t) {
  return {a.r + (b.r - a.r) * t, a.g + (b.g - a.g) * t, a.b + (b.b - a.b) * t};
}

// One tint per depth band with a fine engraved rule along the isobath.
// Use the local slope to keep the rule thin on flats and visible on cliffs.
inline Colour print(float depth, float dx, float dy, float light, int px, int py, unsigned grain) {
  const float slope = std::sqrt(dx * dx + dy * dy + .0004f);
  constexpr Colour edge{39, 73, 70};
  Colour colour;
  float shade;
  if (depth <= 0) {
    const float elevation = -depth;
    const float vegetation = std::clamp((elevation - 1.5f) * .13f, 0.f, 1.f);
    colour = mix({241, 218, 163}, {162, 179, 134}, vegetation);
    colour = mix(colour, {218, 212, 178}, std::clamp((elevation - 12) * .03f, 0.f, 1.f));
    // A north-west light picks out headlands. Hatching follows the steep
    // faces, with a stippled strip on exposed sand.
    shade = light * 39 - (((px + py * 2) % 13 < 3) ? vegetation * 13 : 0);
    if (elevation < 2 && (grain & 31u) == 0) shade -= 44;
    const float contour = std::abs(elevation - 6 * std::round(elevation / 6));
    if (elevation > 3 && contour < .18f * slope) shade -= 23;
  } else {
    const int band = std::min(7, int(depth * .5f));
    colour = mix(bands[band], bands[std::min(7, band + 1)], (depth - band * 2) * .16f);
    const float contour = std::abs(depth - 2 * std::round(depth * .5f));
    const float line = depth > 1 ? std::clamp(1.2f - 3.5f * contour / slope, 0.f, 1.f) : 0;
    shade = 8 * light - line * 39;
    if (depth < 1.5f && (grain & 63u) == 0) shade -= 36;
  }
  shade += int(grain >> 28) - 7;
  colour = {colour.r + shade, colour.g + shade, colour.b + shade};
  return mix(colour, edge, std::clamp(1.65f - 3 * std::abs(depth) / slope, 0.f, 1.f));
}

// Reconstruct the survey's 2 m cells at print scale. Interpolating the light
// across cell boundaries smooths the shading without moving the contours.
template <typename Pixel>
void render(Pixel* pixels) {
  constexpr int span = 2 * density;
  unsigned seed = 147;
  for (int y = 0; y < height; y += 2) {
    for (int x = 0; x < width; x += 2) {
      const auto sample = [](int east, int south) {
        return static_cast<float>(Fshing::surveyDepth(west + east, north + south));
      };
      const float a = sample(x, y), b = sample(x + 2, y);
      const float c = sample(x, y + 2), d = sample(x + 2, y + 2);
      auto relief = [&](int east, int south) {
        const float rise = sample(east + 2, south + 2) - sample(east - 2, south - 2);
        return rise / (2 + std::abs(rise));
      };
      const float nw = relief(x, y), ne = relief(x + 2, y);
      const float sw = relief(x, y + 2), se = relief(x + 2, y + 2);
      for (int j = 0; j < span; ++j) {
        const float v = (j + .5f) / span;
        const float left = a + (c - a) * v, right = b + (d - b) * v;
        const float l = nw + (sw - nw) * v, r = ne + (se - ne) * v;
        const int py = y * density + j;
        for (int i = 0; i < span; ++i) {
          const float u = (i + .5f) / span;
          const float depth = left + (right - left) * u;
          const float dy = (c - a) + ((d - b) - (c - a)) * u;
          const int px = x * density + i;
          seed = seed * 1664525u + 1013904223u;
          const Colour p = print(depth, (right - left) * .5f, dy * .5f, l + (r - l) * u, px, py, seed);
          const auto channel = [](float value) { return static_cast<unsigned char>(std::clamp(value, 0.f, 255.f)); };
          pixels[py * columns + px] = Pixel(channel(p.r), channel(p.g), channel(p.b));
        }
      }
    }
  }
}

} // namespace SoundChart
