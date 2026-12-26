"""Soundings shared by the Blender sailing basin and the in-game chart.

The seabed is laid out on a two-metre grid in game coordinates. Projecting
the emerged terrain onto that grid also records reefs and sea stacks. Height
is positive up in Blender, depth is positive down on the nautical chart.
"""

from bisect import bisect_left
from functools import lru_cache
from math import atan2, ceil, cos, floor, hypot, sin, tau
from pathlib import Path

EXTENT = 168
SPACING = 2
WIDTH = 2 * EXTENT // SPACING + 1


def fade(t):
    t = max(0., min(1., t))
    return t * t * (3 - 2 * t)


@lru_cache(maxsize=8192)
def sample(x, y):
    value = (x * 9413839 ^ y * 19349663) & 0xffffffff
    value = ((value ^ (value >> 15)) * 0x7feb352d) & 0xffffffff
    value = ((value ^ (value >> 16)) * 0x846ca68b) & 0xffffffff
    return ((value ^ (value >> 16)) & 0xffff) / 32767.5 - 1


def noise(x, y):
    i, j = floor(x), floor(y)
    u, v = fade(x - i), fade(y - j)
    a = sample(i, j) * (1 - u) + sample(i + 1, j) * u
    b = sample(i, j + 1) * (1 - u) + sample(i + 1, j + 1) * u
    return a * (1 - v) + b * v


class Soundings:
    def __init__(self, profile):
        self.sections = list(profile)
        self.angles = [a for a, *_ in self.sections]
        self.height = {}

    def shelf(self, x, y):
        # Each sector intersects one shoreline. The ocean opens to the south.
        a = atan2(y - 17, x)
        if a < 1.5:
            a += tau
        index = bisect_left(self.angles, a)
        if index == 0 or index == len(self.angles):
            return 300
        b, start, *_ = self.sections[index - 1]
        c, end, *_ = self.sections[index]
        return start + (end - start) * (a - b) / (c - b) - hypot(x, y - 17)

    def bottom(self, x, y):
        shore = self.shelf(x, y)
        # A scoured passage runs out past the oil platform. Broad, crooked
        # sandbanks separate it from the four shallower fishing grounds.
        u = x + 5.6 * noise(x / 27, y / 26)
        v = y + 4.8 * noise(y / 22, x / 30)
        channel = u - 31 * sin(v / 29 - .93) - 5
        bank = 7.9 + 1.8 * noise(u / 45, v / 37) + 2.1 * fade((v - 55) / 98)
        bank += 5.9 * fade(1 - abs(channel) / 36) + 1.2 * noise(u / 13, v / 11)
        for cx, cy, rx, ry, least in (
                (-76, 1, 53, 25, 1.92), (-54, 2, 24, 15, 2.32),
                (86, 6, 33, 28, 2.02), (-3, -38, 28, 19, 2.56),
                (66, 23, 25, 28, 2.54), (22, 91, 26, 23, 2.78),
                (18, 70, 17, 12, 4.62), (-48, 65, 36, 18, 3.16),
                (-64, -62, 32, 32, 2.76), (74, -58, 26, 31, 3.06)):
            radius = ((u - cx) / rx)**2 + ((v - cy) / ry)**2
            bank = min(bank, least + 6.8 * radius)
        # The quays run under the towns and the shore slopes continuously
        # below the waterline. Leave clearance under a heeling hull.
        for cx, cy in ((-98, 0), (98, 5), (20, 106)):
            distance = hypot(x - cx, y - cy)
            bank = min(bank, 1.84 + .0019 * distance**2)
        bed = min(bank, .14 + .237 * max(0., shore))
        bed += (.24 * noise(u / 6, v / 6) + .107 * noise(x / 2.9, y / 3.5)) * fade(shore / 9)
        room = min(103 - abs(x), y + 93)
        bed = max(bed, 1.6 * fade(room / 3))
        return -bed

    def project(self, points):
        # Sample only upward land faces. Ignore foliage, spars and buildings.
        x0, y0, z0 = points[0]
        for i in range(2, len(points)):
            x1, y1, z1 = points[i - 1]
            x2, y2, z2 = points[i]
            dx, dy, ex, ey = x1-x0, y1-y0, x2-x0, y2-y0
            normal = dx * ey - dy * ex
            if normal < 1e-7:
                continue
            xlo, xhi = max(-EXTENT, min(x0, x1, x2)), min(EXTENT, max(x0, x1, x2))
            ylo, yhi = max(-EXTENT, min(y0, y1, y2)), min(EXTENT, max(y0, y1, y2))
            for y in range(ceil(ylo / SPACING) * SPACING, floor(yhi) + 1, SPACING):
                for x in range(ceil(xlo / SPACING) * SPACING, floor(xhi) + 1, SPACING):
                    u = ((x-x0) * ey - (y-y0) * ex) / normal
                    v = ((y-y0) * dx - (x-x0) * dy) / normal
                    if u >= 0 and v >= 0 and u + v <= 1:
                        height = z0 + u * (z1 - z0) + v * (z2 - z0)
                        self.height[x, y] = max(height, self.height.get((x, y), -100))

    def header(self):
        # Decimetres give enough resolution for a draft reading at helm scale.
        samples = []
        for y in range(-EXTENT, EXTENT + 1, SPACING):
            for x in range(-EXTENT, EXTENT + 1, SPACING):
                samples.append(round(-10 * self.height[x, y]))
        rows = ["    " + ", ".join(map(str, samples[i:i+20])) + "," for i in range(0, len(samples), 20)]
        header = f"""// Derived from the Blender Coast mesh by Art/survey.py. Rebuild with Art/export.py -- Coast.
#pragma once

#include <algorithm>
#include <cmath>

namespace Fshing {{

// Coordinates and depths are metres. Negative soundings indicate land elevation.
inline double surveyDepth(double x, double y) {{
  constexpr int width = {WIDTH};
  constexpr double extent = {EXTENT};
  constexpr double spacing = {SPACING};
  static constexpr short decimetres[width * width] = {{
{chr(10).join(rows)}
  }};
  const double col = (std::clamp(x, -extent, extent) + extent) / spacing;
  const double row = (std::clamp(y, -extent, extent) + extent) / spacing;
  const int i = std::min(width - 2, static_cast<int>(col));
  const int j = std::min(width - 2, static_cast<int>(row));
  const short* cell = decimetres + j * width + i;
  const double north = std::lerp(cell[0], cell[1], col - i);
  const double south = std::lerp(cell[width], cell[width + 1], col - i);
  return .1 * std::lerp(north, south, row - j);
}}

}} // namespace Fshing
"""
        path = Path(__file__).resolve().parents[1] / "Source" / "Fshing" / "Survey.h"
        if not path.exists() or path.read_text() != header:
            path.write_text(header)
