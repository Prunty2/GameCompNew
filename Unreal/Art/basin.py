"""The Sound and its separate fishing stage. Metres, Z up, still water at Z = 0."""

from math import atan2, cos, hypot, pi, sin, tau
from random import Random

import bpy
from mathutils import Vector


def fade(low, high, value):
    t = max(0., min(1., (value - low) / (high - low)))
    return t * t * (3 - 2 * t)


class Landscape:
    """A single mesh with a small swatch library for the vertex-colour exporter."""

    def __init__(self, seed):
        self.rng = Random(seed)
        self.vertices = []
        self.faces = []
        self.indices = []
        self.slots = {}
        self.smooth_faces = 0

    def point(self, xyz):
        self.vertices.append(xyz)
        return len(self.vertices) - 1

    def face(self, colour, *indices):
        self.faces.append(indices)
        self.indices.append(self.slots.setdefault(colour, len(self.slots)))

    def strip(self, bottom, top, colour):
        for i in range(len(bottom)):
            self.face(colour, bottom[i-1], bottom[i], top[i], top[i-1])

    def finish(self, name):
        mesh = bpy.data.meshes.new(name)
        mesh.from_pydata(self.vertices, [], self.faces)
        for colour in self.slots:
            mat = bpy.data.materials.new(f"{name}_{colour}")
            mat.use_nodes = True
            bsdf = next(n for n in mat.node_tree.nodes if n.type == "BSDF_PRINCIPLED")
            rgba = (*(((int(colour[i:i+2], 16) / 255 + .055) / 1.055) ** 2.4
                      for i in (0, 2, 4)), 1.)
            mat.diffuse_color = rgba
            bsdf.inputs["Base Color"].default_value = rgba
            bsdf.inputs["Roughness"].default_value = .87
            mesh.materials.append(mat)
        mesh.polygons.foreach_set("material_index", self.indices)
        for i in range(self.smooth_faces):
            mesh.polygons[i].use_smooth = True
        mesh.update()
        bpy.context.collection.objects.link(bpy.data.objects.new(name, mesh))
        bpy.context.view_layer.update()


# Deep shadow, exposed face, weathered crown. Ledges are cut on a shared dip.
SHALE = (("353f48", "5d6368", "848270"), ("393e45", "635e5a", "92816b"),
         ("313d42", "515a5b", "737657"), ("43454b", "737170", "a39a85"))
SLATE = (("183445", "305366", "50827a"), ("162e41", "334b59", "628077"),
         ("193349", "385164", "587379"), ("20394a", "3f5962", "6b856b"))


def rock(scene, p, rx, ry, height, colours, sides=6, spire=False):
    """Fractured block, embedded by its lower third. Long joint faces on sea stacks."""
    rng = scene.rng
    x, y, z = p
    angle = rng.random() * tau
    lean = rng.uniform(-.42, .42)
    tilt = rng.uniform(-.19, .19)
    corners = []
    for i in range(sides):
        a = angle + (i + rng.uniform(-.18, .18)) * tau / sides
        radius = rng.uniform(.79, 1.18)
        corners.append((radius * cos(a), radius * sin(a), rng.uniform(-.12, .08)))
    if spire:
        rings = ((-.28, 1.), (.22, .86), (.27, .67), (.75, .56), (.92, .42), (1., .25))
    else:
        rings = ((-.67, .83), (.4, 1.), (.96, .64))
    for k, (level, scale) in enumerate(rings):
        ring = []
        for u, v, chip in corners:
            r = scale * rng.uniform(.87, 1.11)
            ring.append(scene.point((x + rx * (u * r + lean * level),
                                     y + ry * (v * r + .18 * level),
                                     z + height * (level + (tilt * u + chip) * scale))))
        if k:
            for i in range(sides):
                colour = colours[0 if k == 1 else 1]
                if spire and k == 3:
                    colour = rng.choice(colours[:2])
                scene.face(colour, prev[i-1], prev[i], ring[i], ring[i-1])
        prev = ring
    scene.face(colours[2], *ring)


def chip(scene, p, radius, colour):
    """A partly buried, wind-rounded piece of shingle."""
    x, y, z = p
    angle = scene.rng.random() * tau
    ring = [scene.point((x + radius * cos(a), y + radius * .76 * sin(a), z - .32 * radius))
            for a in (angle + i * tau / 5 for i in range(5))]
    tip = scene.point((x + .25 * radius, y, z + scene.rng.uniform(.25, .83) * radius))
    for i in range(5):
        scene.face(colour, ring[i-1], ring[i], tip)


# Needles move from blue-black in the notches to lichen-green at the crown.
FIRS = (("19383b", "285144", "42654c"), ("1c363d", "2d4c4a", "416458"),
        ("203e3a", "365746", "617342"), ("253e41", "34534b", "547057"),
        ("273938", "47543a", "67754e"))
MIST = (("3c555e", "486463", "54726c"), ("415761", "47626a", "567078"),
        ("465a5d", "546867", "697768"))


def fir(scene, p, height, detail):
    rng = scene.rng
    x, y, z = p
    radius = height * rng.uniform(.116, .234)
    wind = rng.uniform(-.07, .07) * height
    phase = rng.random() * tau
    shades = rng.choice(MIST if detail == 0 else FIRS)
    if detail == 2:
        # High, broken skirts on the closest trees let trunks show against the sky.
        trunk = [scene.point((x + .096 * radius * cos(i * pi / 2),
                              y + .096 * radius * sin(i * pi / 2), z - .14 * height))
                 for i in range(4)]
        tip = scene.point((x + wind * .7, y, z + .69 * height))
        for i in range(4):
            scene.face("503f35", trunk[i-1], trunk[i], tip)
    tiers, sides = ((2, 4), (4, 7), (5, 12))[detail]
    start = (-.1, -.06, rng.uniform(.13, .28))[detail]
    for k in range(tiers):
        t = k / tiers
        base = start + (.84 - start) * t
        peak = min(1., base + (1. - base) * .23 + 1.12 / tiers)
        width = radius * (1 - .83 * t) * rng.uniform(.81, 1.27)
        phase += 2.4
        ring = []
        for i in range(sides):
            a = phase + i * tau / sides
            r = width * rng.uniform(.71, 1.28)
            if detail and i % 2:
                r *= .57 if detail == 2 else .83
            ring.append(scene.point((x + wind * base + r * cos(a), y + r * sin(a),
                                     z + base * height + (.7 * width - r) * .49)))
        tip = scene.point((x + wind * peak, y, z + height * peak))
        shade = shades[min(2, int(t * 3))]
        for i in range(sides):
            scene.face(shade, ring[i-1], ring[i], tip)
        if detail == 2:
            scene.face(shades[0], *reversed(ring))


def triangle_point(scene, a, b, c):
    """Place roots exactly on the triangulated slope, including on steep ground."""
    u = scene.rng.random()
    v = scene.rng.random()
    if u + v > 1:
        u, v = 1 - u, 1 - v
    return tuple(x + (y - x) * u + (z - x) * v
                 for x, y, z in zip(*(scene.vertices[i] for i in (a, b, c))))


def ranges(scene):
    """Two overlapping ridgelines with a low, distant saddle beyond Rig Deep."""
    rng = scene.rng
    for layer, radius in enumerate((520, 302)):
        shades = (("8c9da6", "98a8ac", "a9b6b6", "bdc5bf", "d8d9cc"),
                  ("526a71", "5e777c", "688489", "7e9294", "8b9fa1"))[layer]
        count = 420
        rows = []
        for i in range(count):
            a = i * tau / count
            t = a + layer * 2.38
            north = fade(.52, .94, sin(a))
            wave = .49 + .19 * sin(7*t) + .15 * cos(11*t) + .11 * sin(18*t)
            crag = .14 * abs(sin(39*t)) + .049 * cos(63*t) + rng.uniform(-.04, .04)
            summit = radius * (.078 + (.27 - .096 * layer) * (wave + crag))
            summit *= 1 - north * .76
            centre = radius + 24 * cos(6*t) + 21 * sin(4*t) + 152 * north
            row = []
            for j, f in enumerate((0, .18, .32, .51, .71, .89, 1., .81, .17, 0)):
                r = centre + (j - 6) * radius * .057 + rng.uniform(-6, 6)
                h = -6 + summit * f * (1 + .085 * sin(19*t + j*.7) + rng.uniform(-.04, .04))
                row.append(scene.point((r * cos(a), 17 + r * sin(a), h)))
            rows.append(row)
        for i, row in enumerate(rows):
            last = rows[i-1]
            for j in range(1, len(row)):
                a, b, c, d = last[j-1], last[j], row[j], row[j-1]
                height = scene.vertices[c][2]
                tone = min(4, int(max(0., height / radius * 10 + rng.uniform(0, .88))))
                scene.face(shades[tone], a, b, c)
                scene.face(shades[tone], a, c, d)
                if layer and 2 <= j <= 6 and height > 12:
                    for _ in range(rng.randint(1, 3)):
                        p = triangle_point(scene, a, c, rng.choice((b, d)))
                        fir(scene, p, rng.uniform(6., 15.), 0)


# From the west headland around the southern bay to the east headland.
# X, Y, height of the first bluff, beach fraction. Shoal sand sweeps up the west.
COASTLINE = (
    (-241, 234, 0, 0), (-186, 166, 15, .2), (-137, 114, 23, .1),
    (-110, 89, 9, .3), (-116, 66, 3, 1), (-111, 40, 5, .8),
    (-125, 25, 1, 1), (-129, 11, 1, 1), (-127, -13, 1, 1),
    (-123, -24, 3, .75), (-108, -34, 8, .1), (-115, -53, 14, .25),
    (-131, -91, 5, 1), (-118, -107, 3, 1), (-87, -111, 15, .35),
    (-66, -119, 23, 0), (-42, -108, 9, .1), (-19, -98, 4, .55),
    (10, -110, 1, 1), (38, -107, 2, 1), (54, -99, 5, .5),
    (78, -101, 12, .1), (119, -119, 19, .15), (122, -81, 25, 0),
    (106, -51, 11, .07), (116, -39, 7, .46), (125, -22, 3, .65),
    (129, -12, 1, .8), (127, 18, 1, 1), (124, 30, 1, .6),
    (110, 44, 11, .18), (118, 69, 22, 0), (113, 95, 17, 0),
    (129, 126, 7, .5), (162, 163, 13, .1), (220, 234, 0, .1),
)


def shore_profile():
    # Sample by bearing to keep each cross section disjoint around the bays.
    controls = []
    for x, y, h, sand in COASTLINE:
        a = atan2(y-17, x)
        if a < 1.5:
            a += tau
        controls.append((a, hypot(x, y-17), h, sand))
    for (a, r, h, sand), (b, s, k, beach) in zip(controls, controls[1:]):
        steps = max(1, round((b-a) * (r+s) * .25))
        for i in range(steps):
            t = i / steps
            u = fade(0, 1, t)
            yield a + (b-a) * t, r + (s-r) * u, h + (k-h) * u, sand + (beach-sand) * u


def dock_clearance(x, y):
    return max(abs(y - (0 if x < 0 else 5)) - 20., abs(x) - 135.)


def hillside(scene):
    rng = scene.rng
    rows = []
    depths = (-2, 0, .85, 2.1, 3.8, 6, 8.5, 12, 16, 21, 27, 35, 46, 59, 73, 89, 116, 160)
    for a, radius, bluff, sand in shore_profile():
        row = []
        cut = sin(58*a) + .61 * cos(91*a) + .32 * sin(187*a)
        radius += cut * 1.45
        for j, dist in enumerate(depths):
            r = radius + dist + rng.uniform(-.27, .27)
            x, y = r * cos(a), 17 + r * sin(a)
            shelves = 1. + .19 * cos(28*a) + .116 * cut + rng.uniform(-.12, .12)
            ramp = fade(0, 6 + sand * 17, dist)
            h = (bluff * shelves * ramp + min(1.5, dist * (.4 - .25 * sand)))
            h += fade(8, 69, dist) * (15 + 11 * sin(9*a) + 6 * cos(17*a) + 3 * cut)
            h += fade(23, 92, dist) * (7 + 5 * sin(.1*dist + 24*a) + rng.uniform(-3, 3))
            h *= 1 - fade(83, 160, dist)
            h *= 1 - fade(186, 228, y)
            # Leave room for the diagonal of a shoreline cell across a deck corner.
            h = min(h, 1.04 + .93 * max(0, dock_clearance(x, y) - 3.5))
            if j == 0 or j == len(depths)-1 or y >= 228:
                h = -3
            row.append(scene.point((x, y, h)))
        rows.append((row, sand))
    grass_banks = []
    for i in range(1, len(rows)):
        row, sand = rows[i]
        last, _ = rows[i-1]
        for j in range(1, len(row)):
            a, b, c, d = last[j-1], last[j], row[j], row[j-1]
            for triangle in ((a, b, c), (a, c, d)):
                p = triangle_point(scene, *triangle)
                x, y, z = p
                steep = abs(scene.vertices[b][2] - scene.vertices[a][2]) / (depths[j] - depths[j-1])
                beach = j < 3 + 5 * sand + rng.uniform(-.8, .8) and sand > .36
                if beach:
                    tones = ("987c58", "ae926e") if z < .45 else ("ccad78", "d5b984", "e0c594")
                elif j <= 3:
                    tones = ("484e50", "55595b", "676463")
                elif steep > 1.1:
                    tones = ("545b60", "696966", "706d66", "78766c")
                elif j > 12:
                    tones = ("3e5852", "4d635a", "445c59")
                else:
                    tones = ("505d3c", "626c43", "626b4c", "45583f")
                scene.face(rng.choice(tones), *triangle)
                if dock_clearance(x, y) < 4 or z < -.7 or y > 196:
                    continue
                if j <= 8 and rng.random() < (.13 if beach else .55) and (steep < 1.27 or z < 1.8):
                    size = rng.uniform(.35, 1.55) if beach else rng.uniform(1.15, 3.6)
                    rock(scene, p, size, size * rng.uniform(.6, 1.3),
                         size * rng.uniform(.36, 1.37), rng.choice(SHALE))
                if (beach or j == 6) and 3 <= j <= 7 and steep < .77:
                    grass_banks.append(triangle)
                if beach and j <= 6 and rng.random() < .62:
                    for _ in range(5):
                        chip(scene, triangle_point(scene, *triangle),
                             rng.uniform(.09, .51), rng.choice(("967851", "7e7463", "bea577")))
                if z < .9 or beach or j < 5 or j > 15 or steep > 1.34:
                    continue
                grove = sin(.139*x + .057*y) + cos(.22*y) + sin(.28*x - .07*y)
                if rng.random() > .56 + .24 * grove:
                    continue
                detail = 2 if j < 9 else (1 if j < 14 else 0)
                fir(scene, p, rng.uniform(5., 14.) * (1 if detail == 2 else 1.24), detail)
    for _ in range(580):
        a, b, c = rng.choice(grass_banks)
        x, y, z = triangle_point(scene, a, b, c)
        if dock_clearance(x, y) < 1 or z < .14:
            continue
        size = rng.uniform(.38, 1.44)
        for i in range(9):
            u, v = cos(i * 2.4), sin(i * 2.4)
            x0, y0 = x + u*.27, y + v*.27
            left = scene.point((x0 - v*.092, y0 + u*.092, z - .22))
            right = scene.point((x0 + v*.092, y0 - u*.092, z - .22))
            fold = scene.point((x0 + u*.08, y0 + v*.08, z - .22))
            tip = scene.point((x0 + (u + .8)*.34, y0 + v*.32, z + size*rng.uniform(.45, 1)))
            colour = rng.choice(("8f813e", "b09a53", "686b37", "c6aa62"))
            scene.face(colour, left, right, tip)
            scene.face(colour, right, fold, tip)
            scene.face(colour, fold, left, tip)


def stacks(scene):
    """Paired, tilted needles and their broken talus mark the two rocky capes."""
    rng = scene.rng
    for x, y, height, radius in (
            (117, 81, 37, 8.7), (111, 86, 24, 5.), (112, 76, 16, 4.3),
            (109, 99, 12, 3.), (109, 106, 6, 3.), (-72, -103, 21, 6.8),
            (-83, -105, 31, 7.8), (-90, -110, 17, 6.), (-67, -98, 12, 4.1),
            (-115, 94, 19, 6.), (-112, 100, 12, 4.)):
        rock(scene, (x, y, -1), radius, radius * .81, height, rng.choice(SHALE), 9, True)
        for _ in range(9):
            a = rng.random() * tau
            r = rng.uniform(.54, 1.22) * radius
            size = radius * rng.uniform(.21, .52)
            rock(scene, (x + r*cos(a), y + r*sin(a), -.8), size, size * .73,
                 height * rng.uniform(.19, .77), rng.choice(SHALE), 6, True)


# The field of view opens out from (-8, 0, -3). Frame the cast between two
# sloping weed beds, leaving a pale, low-contrast channel under the hook.
def basin_floor(x, y):
    edge = abs(y) / (8 + x) + .038 * sin(1.51*x + y*.24) + .02 * sin(.8*y)
    bank = fade(.29, .79, edge + .13*fade(3, 16, x)) * fade(.45, 5, x)
    ripple = .032 * sin(7*x + 1.33*sin(1.7*y) + .8*y) + .024 * cos(2*y + 2.4*x)
    distant = fade(4, 26, x) * (1.55 + .31*sin(y*.52) + .27*cos(x*.57 + y*.37))
    return -6.3 + ripple + distant + (2.1 + .31*sin(x + .63*y)) * bank


def sand(scene):
    rng = scene.rng
    tones = ("bfaf81", "b7ac84", "b0a987", "a8a68a", "9ea48c", "92a18f",
             "899c90", "7f9690", "728d87", "698784", "5d7f7e", "54787b",
             "4a7076", "426972", "3b626d", "355d69", "305665", "2c5160",
             "294e5e", "254b59", "214657", "1c4052")
    for i in range(81):
        row = []
        x0 = -1.6 + i * .134 + i*i * .00262
        for j in range(109):
            x = x0 + rng.uniform(-.041, .041)
            y = (j - 54 + rng.uniform(-.29, .29)) * (.016 * (8 + x0))
            z = basin_floor(x, y)
            row.append(scene.point((x, y, z)))
            if i and j:
                value = max(0, x - 1) * 1.36 + 13 * fade(.18, .82, abs(y)/(8+x))
                value += .66 * sin(7*x + 1.33*sin(1.7*y) + .8*y) + rng.uniform(-.41, .41)
                tone = tones[max(0, min(len(tones)-1, int(value)))]
                scene.face(tone, last[j-1], row[j-1], row[j], last[j])
        last = row
    scene.smooth_faces = len(scene.faces)


def blade(scene, start, direction, width, colours, bend, steps):
    """Tapered, folding ribbon with a raised central vein. Face the dive camera."""
    rng = scene.rng
    width_axis = Vector((0., direction.z, -direction.y)).normalized()
    phase = rng.random() * tau
    for i in range(steps + 1):
        t = i / steps
        mid = start + direction * t - width_axis * (sin(pi*t) * bend)
        span = width * (.12 + sin(pi*t)**.82) * (1 - .26*t)
        offset = width_axis * span + Vector((sin(phase + 4*t) * span, 0, 0))
        left = scene.point(mid - offset)
        right = scene.point(mid + offset)
        crest = scene.point(mid - Vector((.51*span, 0, 0)))
        if i:
            shade = min(len(colours)-1, int((t - .11) * len(colours)))
            scene.face(colours[shade], a, left, crest, b)
            scene.face(colours[max(0, shade-1)], b, crest, right, c)
        a, b, c = left, crest, right


KELP = (("184639", "398656", "7fb552", "c4cc65"),
        ("15484c", "1b7765", "3dad77", "74d493"),
        ("394829", "818d35", "c6ae49", "e4cb69"),
        ("195350", "27776b", "42ad90", "7bc698"))
DISTANT = ("153949", "19505a", "22656a", "337576")


def kelp(scene, x, y, height, palette):
    """A sinuous stipe carrying alternating folded blades along its length."""
    rng = scene.rng
    phase = rng.random() * tau
    z = basin_floor(x, y) - .14
    height = min(height, -z - .53)
    length = rng.uniform(.14, .22) * height
    count = rng.randint(13, 20)
    for i in range(count+1):
        t = i/count
        p = Vector((x + .11 * sin(t * 6 + phase), y + height * (
            .069 * sin(6.5*t + phase) + .088*t), z + t * height))
        radius = .009 * height * (1 - .7*t)
        ring = [scene.point(p + Vector((radius*cos(a), radius*sin(a), 0)))
                for a in (0, pi/2, pi, pi*1.5)]
        if i:
            scene.strip(prev, ring, palette[1])
        prev = ring
        if i < 2 or rng.random() < .08:
            continue
        side = 1 if i % 2 else -1
        reach = length * (.42 + .62*sin(t*pi)) * rng.uniform(.75, 1.15)
        vec = Vector((rng.uniform(-.65, .65), side * rng.uniform(.51, 1.), .3 + .71*t))
        blade(scene, p, vec * reach, reach * rng.uniform(.08, .15),
              palette, side * reach * rng.uniform(.01, .26), 4)


def grass(scene, p, size, palette):
    rng = scene.rng
    for i in range(7):
        a = i * 2.4
        direction = Vector((cos(a) * .59, sin(a) * .68 + .16, rng.uniform(.45, 1.25)))
        blade(scene, Vector(p), direction * size, size * rng.uniform(.04, .105),
              palette, rng.uniform(-.16, .17)*size, 3)


def sponge(scene, p, size):
    """Small colonies of flared, hollow cup sponges with warm rims."""
    rng = scene.rng
    x, y, z = p
    palette = rng.choice((("a7453e", "ec8057", "ffb674", "702f36"),
                          ("9a4f52", "d97879", "f5b997", "6a3546")))
    for _ in range(rng.randint(3, 6)):
        a = rng.random() * tau
        h = rng.uniform(.51, 1.27) * size
        dx, dy = .57*h*cos(a), .57*h*sin(a)
        for j, (t, radius) in enumerate(((-.25, .09), (.86, .19), (1, .24),
                                         (1, .16), (.55, .08))):
            ring = [scene.point((x + dx*(.5+t) + h*radius*cos(b),
                                 y + dy*(.5+t) + h*radius*sin(b), z + h*t))
                    for b in (i * tau/7 for i in range(7))]
            if j:
                scene.strip(prev, ring, palette[j-1])
            prev = ring
        scene.face(palette[-1], *ring)


def reef(scene, side):
    """Outcrops and ribbon weed at the near and far lips of the bowl."""
    rng = scene.rng
    ledges = []
    for i in range(17):
        x = 2.1 + i * 1.11
        fraction = .39 + .066 * sin(i*.73 + side) - .008*i
        for j in range(5):
            cx = x + rng.uniform(-.58, .58)
            cy = (8 + cx) * (fraction + j*.025 + rng.uniform(-.035, .035)) * side
            r = rng.uniform(.23, .58) * (1 + .067*cx)
            tint = rng.choice(SLATE) if x < 7 else ("193b4d", "234a5a", "315962")
            rock(scene, (cx, cy, basin_floor(cx, cy)), r, r*1.23, r*rng.uniform(.58, 1.34), tint)
            if i < 6 and j in (1, 3) and r > .36:
                cap = scene.faces[-1]
                ledges.append(sum((Vector(scene.vertices[k]) for k in cap), Vector()) / len(cap))
    for i in range(12):
        x = rng.uniform(.75, 4.8)
        y = (x + 8) * side * rng.uniform(.42, .74)
        z = basin_floor(x, y) - .08
        colour = rng.choice(KELP)
        size = rng.uniform(.77, 1.79)
        for j in range(9):
            h = rng.uniform(.57, 1.25) * size
            vec = Vector((.27*cos(j*2.4), .59*sin(j*2.4) - .14*side, 1)) * h
            blade(scene, Vector((x, y, z)), vec, h*.043, colour, rng.uniform(-.33, .31)*h, 6)
    # Deeper groves lean with the current. Keep their curled tips below the surface.
    for i in range(10):
        x = rng.uniform(5.2, 15.3)
        y = (8+x) * side * rng.uniform(.26, .46)
        kelp(scene, x, y, rng.uniform(1.33, 3.17), DISTANT)
    for i in range(4):
        x = rng.uniform(.82, 3.4)
        y = (8+x) * side * rng.uniform(.49, .72)
        kelp(scene, x, y, rng.uniform(2.2, 4.66), KELP[(i + side) % 4])
    return ledges


def seabed(scene):
    rng = scene.rng
    sand(scene)
    # Talus fingers descend from the margins, in progressively cooler colours.
    for side in (-1, 1):
        for i in range(19):
            cx = 1.75 + i * .91 + rng.uniform(-.36, .36)
            slope = .45 + .086*sin(i * .82 + side) + rng.uniform(-.03, .07)
            for j in range(9):
                x = cx + rng.uniform(-.55, .55)
                y = side * (8 + x) * (slope + j * .033 + rng.uniform(-.043, .043))
                z = basin_floor(x, y)
                radius = (.09 + j*.122) * rng.uniform(.42, 1.43) * (1 + x*.046)
                height = min(-z - .89, radius * rng.uniform(.56, 1.28))
                tint = rng.choice(SLATE) if x < 10 else ("17394b", "1f4555", "2b5a62")
                if height > 0:
                    rock(scene, (x, y, z), radius, radius * .86, height, tint)
    # Pockets of shell grit, with a few pale fragments scattered across the sand.
    for _ in range(126):
        cx = rng.uniform(.14, 10.)
        cy = (cx + 8) * rng.uniform(-.72, .72)
        for _ in range(rng.randint(7, 13)):
            x = cx + rng.uniform(-.46, .46)
            y = cy + rng.uniform(-.52, .52)
            radius = rng.uniform(.023, .135) * (.44 + fade(.12, .68, abs(y)/(8+x)))
            colour = rng.choice(("517071", "7f9082", "425f61", "536664", "bcb694", "dbc99c"))
            chip(scene, (x, y, basin_floor(x, y)), radius, colour)
    for side in (-1, 1):
        for i in range(9):
            x = 5.7 + i*1.81
            y = side * (x+8) * rng.uniform(.26, .63)
            kelp(scene, x, y, rng.uniform(1.6, 3.9), DISTANT)
        for x, fraction, height in ((1.13, .623, 5.36), (1.56, .666, 4.13), (2.76, .543, 3.17),
                                    (3.41, .62, 4.45), (4.93, .454, 2.63), (6.42, .53, 3.18)):
            y = side * (8+x) * (fraction + rng.uniform(-.032, .032))
            kelp(scene, x, y, height * rng.uniform(.9, 1.07), rng.choice(KELP))
        for i in range(61):
            x = rng.uniform(.94, 11.8)
            y = side * (8+x) * rng.uniform(.29, .72)
            palette = rng.choice(KELP) if x < 6.4 else DISTANT
            grass(scene, (x, y, basin_floor(x, y) - .061), rng.uniform(.26, .86), palette)
        for i in range(8):
            x = rng.uniform(1.34, 6.3)
            y = side * (8+x) * rng.uniform(.35, .61)
            sponge(scene, (x, y, basin_floor(x, y)), rng.uniform(.18, .49))
    for ledge in reef(scene, -1) + reef(scene, 1):
        sponge(scene, ledge, rng.uniform(.19, .41))


def build(name):
    scene = Landscape(147)
    if name == "Coast":
        ranges(scene)
        hillside(scene)
        stacks(scene)
    elif name == "Seabed":
        seabed(scene)
    else:
        raise ValueError(f"Unknown basin asset {name!r}")
    scene.finish(name)
