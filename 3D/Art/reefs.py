"""Habitat silhouettes beyond the playable fish plane, looking along +X."""

from math import cos, sin, tau

from mathutils import Vector

from basin import basin_floor
from port import Yard


def crag(g, x, y, radius, height):
    """Layered, broken outcrop with an embedded foot and a living crown."""
    z = basin_floor(x, y)
    n = 9
    top = z + height
    for j, (h, r) in enumerate(((-.34, 1), (.25, .96), (.75, .78), (1, .53))):
        ring = []
        for i in range(n):
            a = i * tau / n
            scale = radius * r * g.rng.uniform(.82, 1.12)
            ring.append((x + .74 * scale * cos(a), y + scale * sin(a),
                         z + h * height + g.rng.uniform(-.066, .066)))
        if j:
            faces = [(i, (i+1) % n, n + (i+1) % n, n + i) for i in range(n)]
            g.part(("ink", "slate", "harbor")[j-1], prev + ring, faces)
        prev = ring
    g.part("fir", ring, [tuple(range(n))])
    return Vector((x, y, top - .16))


def taper(g, start, path, m="cedar"):
    a = Vector(start)
    for dx, dy, dz, r, end in path:
        b = a + Vector((dx, dy, dz))
        axis = (b - a).normalized()
        g.pipe(m, a - axis * r * .36, b + axis * end * .36, r, 8, end)
        a = b
    return a


def snags(g):
    for s, x, h in [(-1, 5.44, 1), (1, 8.58, .66)]:
        y = -5.28 if s == -1 else 6.33
        p = crag(g, x, y, 1.84, .85)
        for i in range(9):
            a = i * tau / 9
            u, v = .85 * cos(a), 1.55 * sin(a)
            taper(g, p, [(u, v, .31, .25, .179), (.29 * u, .54 * v, -.55, .19, .115),
                         (.08 * u, .45 * v, -1.05, .119, .021)], "tar")
        crotch = taper(g, p, [(.19, -.52*s, .88*h, .55, .37), (-.2, -1.27*s, 1.11*h, .39, .29)])
        elbow = taper(g, crotch, [(.28, -.82*s, .88*h, .325, .21)])
        leader = taper(g, elbow, [(.52, -.34*s, 1.12*h, .23, .141)])
        taper(g, leader, [(.18, -.36*s, .33*h, .149, .11)])
        limb = taper(g, crotch, [(-.23, -1.32*s, .43, .214, .149), (.46, -1.19*s, .09, .16, .091)])
        taper(g, limb, [(.4, -1.42*s, .66, .114, .033)])
        taper(g, limb, [(-.29, -.26*s, .86, .11, .072), (.08, -.65*s, .49, .08, .024)])
        fork = taper(g, crotch, [(.39, 1.83*s, .44, .18, .13), (.53, .73*s, .84, .14, .081)])
        taper(g, fork, [(-.1, .35*s, .92, .1, .034)])
        taper(g, fork, [(.22, 1.42*s, .61, .078, .013)])
        for j in range(7):
            t = (j + g.rng.uniform(0, .72)) / 4
            root = crotch.lerp(elbow, t) if t < 1 else elbow.lerp(leader, t - 1)
            sign = 1 if j % 2 else -1
            taper(g, root, [(.27, sign * g.rng.uniform(.14, .81), .2, .091, .071),
                             (-.04, sign * g.rng.uniform(.12, .77), g.rng.uniform(.26, .59), .072, .02)], "tar")
        for j in range(14):
            a = j * tau / 14
            r = .17
            g.pipe("fir", p + Vector((r * cos(a), r * sin(a), .06)),
                   p + Vector((.63 * cos(a), .69 * sin(a), g.rng.uniform(.47, 1.28))), .058, 5, .009)


def wreck(g):
    # Each frame follows the curved keel. The starboard planks give way amidships.
    def point(i, side, course):
        t = i / 12
        beam = .11 + 1.45 * (sin(t * 2.71) ** .8)
        sheer = .83 * (2*t - 1)**2
        return Vector((6.94 + 1.05 * (t - .5) + side * beam * (.11 + .89 * course**.55),
                       -4.84 + t * 9.46, -6.49 + sheer + course * 1.92 + t * .38 - side * .23))
    for side in (-1, 1):
        for i in range(13):
            for j in range(4):
                a, b = point(i, side, j/4), point(i, side, (j+1)/4)
                end = .84 if side == -1 and i in (4, 6) and j == 3 else 1.14
                g.spar("tar", a, a.lerp(b, end), .165, .011)
            g.spar("oak", point(i, 0, 0), point(i, side, 0), .16)
            if i == 12:
                continue
            for j in range(7):
                if side == -1 and ((i in (4, 5) and j >= 2) or (i in (3, 6) and j >= 5)):
                    continue
                if side == 1 and i in (8, 9) and j >= 4:
                    continue
                a, b = point(i, side, j/6), point(i+1, side, j/6)
                m = "harbor" if j == 5 else ("rail" if j == 6 else "cedar")
                g.spar(m, a, b, .194 if j == 6 else .293, .015)
        for i in (1, 3, 8, 11):
            a = point(i, side, .76)
            g.spar("deck", point(i, 0, .76), a, .19, .01)
    for j in range(5):
        g.spar("oak", point(12, -1, j/5), point(12, 1, j/5), .34, .013)
    keel = point(3, 0, 0)
    mast = keel + Vector((.83, -1.27, 5.4))
    g.pipe("oak", keel, mast, .179, 10, .113)
    g.pipe("tar", keel.lerp(mast, .93), keel.lerp(mast, .98), .131, 10)
    g.wire("rope", keel.lerp(mast, .95), point(0, 1, 1), .29, .034)
    g.wire("rope", keel.lerp(mast, .9), point(9, 1, 1), .63, .03)
    g.spar("cedar", keel.lerp(mast, .82), keel.lerp(mast, .82) + Vector((-.1, 2.61, -.7)), .128)
    g.ring("iron", point(10, -1, .9) + Vector((-.11, 0, -.33)), (1, 0, 0), .44, .097, 15)
    for i in (1, 2, 7, 8, 11):
        p = point(i, -1, 1)
        for k in range(4):
            t = g.rng.uniform(.21, .82)
            taper(g, p, [(-.28, -.17 + k*.09, .08, .041, .045),
                         (-.09, -.11 + k*.06, -t, .049, .013)], "fir")


def fan(g, root, size, tint):
    def branch(p, angle, length, radius, level):
        angle += g.rng.uniform(-.18, .18)
        tip = p + Vector((g.rng.uniform(-.31, .31), sin(angle), cos(angle))) * length
        g.pipe(tint if level else "rope", p, tip, radius, 5, radius * .66)
        if level:
            for side in (-1, 1):
                branch(tip, angle * .71 + side * g.rng.uniform(.29, .62),
                       length * g.rng.uniform(.64, .82), radius * .694, level - 1)
    for a in (-1.06, -.57, 0, .57, 1.06):
        branch(root, a, size * g.rng.uniform(.24, .33), size * .032, 4)


def colony(g, p, size, tint):
    for i in range(7):
        h = size * g.rng.uniform(.48, 1.28)
        lean = Vector((.46*cos(i * 2.4), .68*sin(i * 2.4), 1)) * h
        n = 9
        for j, (t, r) in enumerate(((0, .09), (.44, .169), (.88, .148), (1, .183), (1, .125), (.66, .065))):
            ring = [p + lean * t + Vector((cos(k*tau/n), sin(k*tau/n), 0)) * r * h for k in range(n)]
            if j:
                faces = [(k, (k+1) % n, n + (k+1) % n, n + k) for k in range(n)]
                g.part(("brick", tint, tint, "rope", "tar")[j-1], prev + ring, faces)
            prev = ring
        g.part("tar", ring, [tuple(range(n))])


def reef(g):
    for x, y, r, h, size, tint in [(5.65, -4.67, 1.46, 1.83, 3.19, "vermilion"),
                                   (6.8, 5.03, 2.11, 1.79, 3.57, "gold"),
                                   (8.3, -2.89, 1.38, .83, 2.17, "gold"),
                                   (5.21, 2.61, 1.19, .71, 1.81, "brick"),
                                   (8.63, 7.09, 2.12, 2.01, 2.18, "vermilion")]:
        root = crag(g, x, y, r, h)
        fan(g, root, size, tint)
        colony(g, root + Vector((-.22 * r, .07, 0)), .29 * size, tint)
    for y, h, tint in [(-3.64, .93, "brick"), (-1.99, .76, "gold"), (3.53, .61, "vermilion")]:
        colony(g, crag(g, 5.07, y, .86, .57), h, tint)


def legs(g):
    for x, width in ((5.54, 5.22), (10.68, 4.46)):
        for s in (-1, 1):
            y = width * s
            g.post("iron", x, y, -6.38, 6.38, .628, n=16)
            g.post("tin", x, y, -.24, .23, .722, n=16)
            for z in (-5.34, -3.08, -1.19):
                g.post("brick", x, y, z, .45, .664, n=16)
                for h in (0, .45):
                    g.post("brass", x, y, z+h, .093, .73, n=16)
                for i in range(9):
                    a = i*tau/9
                    g.post("fir", x+.662*cos(a), y+.662*sin(a), z+.53, g.rng.uniform(.083, .245), .071, .028, 5)
            g.pipe("harbor", (x, y, -5.76), (x, -y, -.32), .248, 10)
            if x < 6:
                g.pipe("ink", (x, y, -.4), (10.68, s*4.46, -5.64), .31, 10)
                g.pipe("tin", (x, y, -5.64), (10.68, s*4.46, -.4), .29, 10)
                p = crag(g, x - .52, y - s*.43, 1.12, 1.12)
                colony(g, p, 1.32, "brick")
            if x > 10:
                g.post("copper", x-.67, y, -6.23, 6.23, .166)
                for z in (-4.6, -2.2, -.45):
                    g.post("iron", x-.67, y, z, .17, .228)
    g.wire("iron", (5.54, -5.22, -.69), (5.54, 5.22, -.69), 1.44, .05)
    g.pipe("iron", (5.24, 0, -3.04), (5.84, 0, -3.04), .426, 12)
    for k in range(6):
        y, z = .31 * cos(k*tau/6), -3.04 + .31 * sin(k*tau/6)
        g.pipe("tin", (5.174, y, z), (5.26, y, z), .056, 6)
    for j in range(16):
        g.ring("iron", (5.54, -5.22+.17*j, -2.63-.175*j),
               (1, 0, 0) if j%2 else (0, 1, 1), .157, .044, 10)


def build(name):
    g = Yard(name)
    {"Snags": snags, "Wreck": wreck, "Reef": reef, "Legs": legs}[name](g)
    g.finish(name)
