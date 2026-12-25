"""The Sound's waterfronts, in metres. +Y reads right in the Unreal approach camera."""

from math import atan2, cos, hypot, pi, sin, tau
from random import Random

import bpy
from mathutils import Euler, Vector


# Hex swatches are sRGB. The remaining columns are roughness, metallic and glow.
PAINT = {
    "tar": ("2b3031", .79), "oak": ("805842", .76), "rope": ("bd9568", .84),
    "deck": ("9c7658", .78), "rail": ("bc966e", .69), "cedar": ("654637", .84),
    "pine": ("2d5042", .86), "fir": ("203e37", .9), "tips": ("466452", .82),
    "shale": ("575960", .88), "lichen": ("757561", .9), "granite": ("727276", .84),
    "harbor": ("355962", .54), "slate": ("35475a", .48), "jade": ("42877f", .57),
    "brick": ("a54932", .66), "vermilion": ("db4c28", .52), "linen": ("f3e5c5", .65),
    "ink": ("142c38", .53), "tin": ("5c7477", .36, .62), "copper": ("9f583e", .44, .52),
    "iron": ("344046", .52, .72), "steel": ("849294", .32, .8), "rubber": ("252729", .87),
    "brass": ("e7ab4f", .34, .68), "gold": ("efaa32", .49), "cream": ("dfd8bc", .57),
    "glass": ("254252", .16, .38), "window": ("f1ae5c", .27, 0, .54),
    "lamp": ("ffb650", .22, 0, 5), "signal": ("ff4527", .24, 0, 7),
    "screen": ("4ae4ce", .24, 0, 2), "chalk": ("fff3d3", .62, 0, .16),
    "plate": ("59676a", .56, .42), "zinc": ("9ea8a5", .37, .73),
    "oxide": ("81432b", .81, .12), "gasket": ("1b2527", .76),
    "flame": ("bf4f27", .45, .17), "diesel": ("255953", .43, .21),
    "damp": ("4a3e34", .54), "slip": ("3c4845", .72, .29),
    "sardine": ("a8c3c1", .3, .51), "frost": ("d4e4dc", .29),
}


def surface(name, variation):
    color, rough, metal, glow = (*PAINT[name], 0, 0)[:4]
    tint = [((int(color[i:i + 2], 16) / 255 + .055) / 1.055) ** 2.4 for i in (0, 2, 4)]
    mat = bpy.data.materials.new(f"Wharf_{name}_{variation}")
    mat.use_nodes = True
    bsdf = next(n for n in mat.node_tree.nodes if n.type == "BSDF_PRINCIPLED")
    rgba = (*[min(1, c * (1 + variation * .075)) for c in tint], 1.)
    mat.diffuse_color = rgba
    bsdf.inputs["Base Color"].default_value = rgba
    bsdf.inputs["Roughness"].default_value = rough - variation * .025
    bsdf.inputs["Metallic"].default_value = metal
    bsdf.inputs["Emission Color"].default_value = rgba
    bsdf.inputs["Emission Strength"].default_value = glow
    return mat


CUBE = [(0, 3, 2, 1), (4, 5, 6, 7), (0, 1, 5, 4), (1, 2, 6, 5),
        (2, 3, 7, 6), (3, 0, 4, 7)]


class Yard:
    """Batch disconnected parts by bevel size. No Blender operators in the part loops."""

    def __init__(self, seed):
        self.rng = Random(seed)
        self.groups = {}

    def part(self, material, verts, faces, edge=0, variation=0):
        vertices, polygons, indices, slots = self.groups.setdefault(edge, ([], [], [], {}))
        start = len(vertices)
        vertices.extend(verts)
        slot = slots.setdefault((material, variation), len(slots))
        for face in faces:
            polygons.append(tuple(start + i for i in face))
            indices.append(slot)

    def finish(self, name):
        mats = {}
        for edge, (vertices, faces, ids, slots) in self.groups.items():
            m = bpy.data.meshes.new(name)
            m.from_pydata(vertices, [], faces)
            for key in slots:
                if key not in mats:
                    mats[key] = surface(*key)
                m.materials.append(mats[key])
            m.polygons.foreach_set("material_index", ids)
            m.update()
            if not edge and name in ("Rig", "Brindle", "Gloam"):
                # Round pipe walls, keeping the ends and flat joinery sharp.
                m.shade_smooth()
                m.set_sharp_from_angle(angle=1.09)
            obj = bpy.data.objects.new(name, m)
            bpy.context.collection.objects.link(obj)
            if edge:
                mod = obj.modifiers.new("Worn arris", "BEVEL")
                mod.width = edge
                mod.segments = 1
                mod.harden_normals = True
                mod.use_clamp_overlap = False
                normals = obj.modifiers.new("Face weighted", "WEIGHTED_NORMAL")
                normals.keep_sharp = True
        bpy.context.view_layer.update()

    def box(self, m, p, size, edge=.011, rot=None, weather=False):
        a, b, c = (v / 2 for v in size)
        points = [Vector((x, y, z)) for z in (-c, c)
                  for x, y in ((-a, -b), (a, -b), (a, b), (-a, b))]
        if rot is not None:
            axis = Euler(rot) if isinstance(rot, tuple) else rot
            for v in points:
                v.rotate(axis)
        self.part(m, [v + Vector(p) for v in points], CUBE,
                  edge, self.rng.randint(-2, 2) if weather else 0)

    def spar(self, m, a, b, width, edge=0):
        axis = Vector(b) - Vector(a)
        self.box(m, Vector(a) + axis / 2, (width, width, axis.length),
                 edge, axis.to_track_quat("Z", "Y"))

    def pipe(self, m, a, b, radius, n=10, top=None):
        axis = Vector(b) - Vector(a)
        q = axis.to_track_quat("Z", "Y")
        points = [Vector(p) + q @ Vector((r * cos(tau * i / n), r * sin(tau * i / n), 0))
                  for p, r in [(a, radius), (b, radius if top is None else top)] for i in range(n)]
        faces = [(i, (i + 1) % n, (i + 1) % n + n, i + n) for i in range(n)]
        self.part(m, points, faces + [tuple(reversed(range(n))), tuple(range(n, n * 2))])

    def post(self, m, x, y, z, height, r, top=None, n=12):
        self.pipe(m, (x, y, z), (x, y, z + height), r, n, top)

    def hose(self, m, path, radius, n=8):
        """Sweep a continuous section through bends without exposed pipe ends."""
        points = list(map(Vector, path))
        verts, faces = [], []
        for i, p in enumerate(points):
            axis = (points[min(len(points)-1, i+1)] - points[max(0, i-1)]).normalized()
            u = axis.orthogonal().normalized() if not i else (u - axis * u.dot(axis)).normalized()
            v = axis.cross(u)
            for j in range(n):
                a = tau * j / n
                verts.append(p + radius * (cos(a)*u + sin(a)*v))
                if i:
                    k, l = i*n + j, i*n + (j+1) % n
                    faces.append((k-n, l-n, l, k))
        self.part(m, verts, faces)

    def ring(self, m, p, normal, r, section, n=20):
        q = Vector(normal).to_track_quat("Z", "Y")
        points, faces = [], []
        for i in range(n):
            t = tau * i / n
            for j in range(6):
                h = tau * j / 6
                a = r + section * cos(h)
                points.append(Vector(p) + q @ Vector((a * cos(t), a * sin(t), section * sin(h))))
                k, l = i * 6, (i + 1) % n * 6
                f = (j + 1) % 6
                faces.append((k + j, l + j, l + f, k + f))
        self.part(m, points, faces)

    def wire(self, m, a, b, drop, r=.021, bulbs=False):
        p = Vector(a)
        for i in range(1, 15):
            t = i / 14
            pt = Vector(a).lerp(Vector(b), t) - Vector((0, 0, 4 * drop * t * (1 - t)))
            self.pipe(m, p, pt, r, 5)
            if bulbs and i % 2:
                x, y, z = pt
                self.post("iron", x, y, z - .11, .12, .052)
                self.post("lamp", x, y, z - .23, .14, .069, .048, 8)
            p = pt

    def letters(self, text, x, y, z, width, m="chalk"):
        # +Y reads left-to-right facing inland in UE. Reverse the mirrored winding.
        font = bpy.data.curves.new("Wharf lettering", "FONT")
        font.body, font.align_x, font.align_y = text, "CENTER", "CENTER"
        font.space_character, font.resolution_u, font.extrude = 1.15, 3, .018
        obj = bpy.data.objects.new("Wharf lettering", font)
        bpy.context.collection.objects.link(obj)
        deps = bpy.context.evaluated_depsgraph_get()
        mesh = bpy.data.meshes.new_from_object(obj.evaluated_get(deps))
        scale = width / obj.dimensions.x
        verts = [(x - .022 - v.co.z * scale, y + v.co.x * scale, z + v.co.y * scale)
                 for v in mesh.vertices]
        self.part(m, verts, [tuple(reversed(f.vertices[:])) for f in mesh.polygons])
        bpy.data.meshes.remove(mesh)
        bpy.data.objects.remove(obj, do_unlink=True)
        bpy.data.curves.remove(font)


def lamp(g, x, y, z):
    g.post("iron", x, y, z, .09, .19)
    g.post("lamp", x, y, z + .09, .32, .13, .16, 8)
    for i in range(4):
        g.post("iron", x + .15 * cos(i * pi / 2), y + .15 * sin(i * pi / 2),
               z + .08, .34, .018, n=6)
    g.post("iron", x, y, z + .41, .16, .24, .05)
    g.post("brass", x, y, z + .57, .06, .035)


def timber_floor(g):
    # Stop the board ends over the alternating lines of joists.
    for i in range(64):
        x = -15.875 + .25 * i
        g.box("deck", (x, 0, 1.42), (.242, 4.8, .16), .005, weather=True)
        for s in (-1, 1):
            g.post("iron", x, 2 * s, 1.498, .006, .021, n=6)
    offset = 0
    for i in range(80):
        x = .15 + .3 * i
        offset = (offset+g.rng.choice([1,2]))%3
        joints = [-12, *range(-6 - offset*2, 12, 6), 12]
        for y0, y1 in zip(joints, joints[1:]):
            g.box("deck", (x, (y0+y1)/2, 1.409), (.291, y1-y0-.012, .182),
                  .004 if i < 25 else 0, weather=True)
    # Tapered splits run with the grain, especially by the fixings.
    for _ in range(430):
        x = g.rng.choice([-.125 - .25*g.rng.randrange(64), .15 + .3*g.rng.randrange(26)])
        x += g.rng.uniform(-.104, .104)
        y = g.rng.uniform(-2.32, 2.32) if x < 0 else g.rng.uniform(-10, 10)
        length = g.rng.uniform(.12, .76)
        if x < 0 and y + length > 2.4:
            y = 2.39 - length
        g.part(g.rng.choice(("oak", "oak", "rail")), [(x+u, y+v*length, 1.503)
               for u, v in [(0, 0), (.012, .28), (.005, 1), (-.005, .62)]], [(0, 1, 2, 3)])


def steel_floor(g):
    # Welded plate modules with recessed seams and two bolted drainage channels.
    for i in range(16):
        x = i - 15.5
        g.box("plate", (x, 0, 1.42), (.986, 4.8, .16), .006, weather=True)
    for i in range(12):
        for j in range(6):
            g.box("plate", (1+i*2, j*4-10, 1.409), (1.984, 3.984, .182), .007, weather=True)
    for s in (-1, 1):
        y = 1.68*s
        g.box("gasket", (-4, y, 1.502), (24, .285, .01), 0)
        for t in (-1, 1):
            g.box("tin", (-4, y+.155*t, 1.508), (24, .054, .016), 0)
        for i in range(160):
            g.box("plate", (-15.925 + .15*i, y, 1.511), (.076, .271, .016), 0, weather=True)
        for i in range(24):
            x = -15.5+i
            g.box("tin", (x, y, 1.518), (.12, .36, .023), 0)
            g.post("steel", x, y, 1.529, .009, .035, n=6)
        # Removable inspection covers outside the marked lane.
        for x, offset in [(1.12, 3.33), (2.52, 3.33), (5.24, 8.34)]:
            y = s*offset
            g.box("iron", (x,y,1.503), (1.29, 1.83, .02), 0)
            g.box("slip", (x,y,1.513), (1.21, 1.75, .015), 0, weather=True)
            for t in (-1, 1):
                g.box("gasket", (x, y + .66*t, 1.523), (.29,.077,.009), 0)
                for u in (-1, 1):
                    g.post("zinc", x+.52*u, y+.79*t, 1.517, .012, .034, n=6)


def dock_fender(g, x, y, nx, ny):
    # A tyre has sidewalls, a broad tread and a real lashing to its pile.
    p = Vector((x, y, .91))
    normal = Vector((nx, ny, 0))
    tangent = Vector((-ny, nx, 0))
    centre = p + .295*normal
    g.ring("rubber", centre, normal, .338, .113, 22)
    for s in (-1, 1):
        g.ring("tar", centre + .088*s*normal, normal, .378, .019, 18)
        g.hose("rope", [p+Vector((0,0,.83)), p+.29*normal+s*.096*tangent+Vector((0,0,.63)),
                        p+.425*normal+s*.096*tangent+Vector((0,0,.36)),
                        p+.31*normal+s*.102*tangent+Vector((0,0,.212)),
                        p+.135*normal+s*.085*tangent+Vector((0,0,.32))], .023, 6)


def deck(g, rig):
    beam = "iron" if rig else "cedar"
    if rig:
        steel_floor(g)
    else:
        timber_floor(g)
    for s in (-1, 1):
        g.box(beam, (-8, 2 * s, 1.16), (16, .28, .4))
        for i in range(6):
            x, y = -15.7 + i * 3.1, s * 2.47
            g.post(beam, x, y, -5, 7.02, .175, .158)
            g.post("tar", x, y, -.62, 1.12, .181)
            g.post("oxide" if rig else "damp", x, y, .46, .19, .18, .168)
            g.post("iron", x, y, 1.73, .12, .167)
            g.post("steel", x, y, 2.02, .034, .17)
            if i in (0, 5):
                lamp(g, x, y, 2.054)
            if i > 0:
                g.wire("gold" if rig else "rope", (x - 3.1, y, 1.9), (x, y, 1.9), .18, .041)
            if i % 2 == 0:
                dock_fender(g, x, y, 0, s)
            if i < 5:
                g.spar(beam, (x, y, .19), (x + 3.1, y, 1.32), .16)
        for i in (1, 2, 3):
            g.box("gold" if rig else "cream", (-16 + i * .25, s * 1.91, 1.505),
                  (.13, .5, .01), 0)
    g.box(beam, (12, 0, 1.05), (24, 24, .54), .033)
    for s in (-1, 1):
        for i in range(7):
            x, y = 4 * i, s * 12
            for a, b in [(x, y), (0, s * (2.5 + 1.55 * i))]:
                g.post(beam, a, b, -5, 7.04, .22)
                g.post("slip" if rig else "damp", a, b, -.74, 1.12, .231)
                g.post("iron", a, b, 1.7, .15, .23)
            if i % 2 == 0:
                lamp(g, x, y, 2.04)
        g.box("gold" if rig else "rail", (12, y, 1.994), (24.2, .145, .14))
        g.box("gold" if rig else "rail", (0, s * 7.28, 1.994), (.145, 9.65, .14))
        for a, b in [(12, y), (0, s * 11.8), (0, s * 4.05), (20, y)]:
            dock_fender(g, a, b, 0 if a else -1, s if a else 0)
        for i in range(6):
            x = -15.7 + i * 3.1
            for j in range(3):
                g.post("rope", x, s * 2.47, 1.565 + .048 * j, .042, .187)
            if i in (1, 4):
                g.pipe("steel", (x - .27, s * 2.47, 2.04), (x + .27, s * 2.47, 2.04), .055)


def pane(g, x, y, z, w, h, light):
    g.box("ink", (x, y, z), (.13, w + .23, h + .25))
    for s in (-1, 1):
        for t in (-1, 1):
            g.box("window" if light else "glass", (x-.08, y+s*w/4, z+t*h/4),
                  (.05, w/2-.012, h/2-.012), 0, weather=True)
    for off in (-.5, 0, .5):
        g.box("cream", (x - .13, y + off * w, z), (.065, .068, h + .14), 0)
        g.box("cream", (x - .13, y, z + off * h), (.07, w + .14, .066), 0)
    g.box("slate", (x - .15, y, z - h / 2 - .1), (.24, w + .3, .095))
    g.box("tin", (x-.152,y,z+h/2+.086), (.256,w+.29,.037), 0)


def lobster_pot(g, x, y, z):
    for level in (0, .19, .42, .65):
        for s in (-1, 1):
            g.box("cedar", (x, y + s * .388, z + level + .052), (1.09, .041, .104), .006, weather=True)
            g.box("oak", (x + s * .546, y, z + level + .052), (.043, .834, .105), .006, weather=True)
    for s in (-1, 1):
        for t in (-1, 1):
            g.box("rail", (x + s * .48, y + t * .31, z + .38), (.076, .084, .76))
        g.box("iron", (x + s * .36, y, z + .764), (.079, .825, .032))
        g.box("iron", (x - .58, y + s * .295, z + .38), (.031, .076, .76))
    for i in range(6):
        g.box("rail", (x, y - .29 + i * .116, z + .72), (1.04, .084, .06), .006, weather=True)
    g.ring("rope", (x, y, z + .805), (0, 0, 1), .213, .041, 12)


def house(g, x, y, w, d, h, tint, tile, store=None, steep=.53):
    eave = 1.5 + h
    peak = eave + steep * w / 2
    g.box(tint, (x + d / 2, y, 1.5 + h / 2), (d, w, h), .033)
    g.part(tint, [(a, y + b, z) for a in (x, x + d)
                  for b, z in [(-w / 2, eave), (w / 2, eave), (0, peak)]],
           [(2, 1, 0), (3, 4, 5), (0, 1, 4, 3), (1, 2, 5, 4), (2, 0, 3, 5)])
    boards = int(w / .23)
    for i in range(boards):
        offset = (i + .5) * w / boards - w / 2
        top = peak - abs(offset) * steep
        g.box(tint, (x - .025, y + offset, (top + 1.5) / 2),
              (.056, w / boards - .009, top - 1.5), 0, weather=True)
    for s in (-1, 1):
        g.box("cream", (x - .065, y + s * (w / 2 - .07), 1.5 + h / 2), (.16, .19, h))
        g.box("ink", (x + d / 2, y + s * w / 2, 1.76), (d, .17, .45))
        for i in range(1, int(d / .37)):
            g.box(tint, (x + .37 * i, y + s * w / 2, 1.5 + h / 2),
                  (.095, .105, h), 0, weather=True)
        extent = w / 2 + .36
        angle = -s * atan2(steep, 1)
        length = extent * hypot(1, steep)
        cy, cz = y + s * extent / 2, peak - steep * extent / 2
        g.box(tile, (x + d / 2, cy, cz), (d + 1.1, length, .18), .02, (angle, 0, 0))
        for i in range(int((d + .85) / .54) + 1):
            g.box(tile, (x - .38 + i * .54, cy, cz + .106),
                  (.049, length, .1), 0, (angle, 0, 0), weather=True)
        g.box("cream", (x - .58, cy, cz), (.14, length + .11, .23), .011, (angle, 0, 0))
        g.pipe("tin", (x - .6, y + s * extent, eave - .22), (x + d + .5, y + s * extent, eave - .22), .104)
        g.pipe("tin", (x + .3, y + s * extent, 1.5), (x + .3, y + s * extent, eave - .22), .071)
        g.spar("oak", (x - .093, y + s * w / 2, eave - .18), (x - .093, y, peak - .19), .16)
    g.pipe(tile, (x - .69, y, peak + .07), (x + d + .65, y, peak + .07), .15)
    g.box("cream", (x - .11, y, eave - .07), (.17, w, .14))
    g.box("brick", (x + d * .76, y - w * .21, peak - .12), (.64, .57, 2.66))
    g.box("slate", (x + d * .76, y - w * .21, peak + 1.16), (.8, .74, .18))
    for j in (0, .34):
        g.post("tin", x + d * .76 - .17 + j, y - w * .21, peak + 1.24, .37, .12)
    if store:
        storefront(g, x, y, w, store)
        ferry = tint in ("slate","jade")
        for i,off in enumerate((-1.44, 0, 1.44)):
            centre_lit = (store == "GEAR") if ferry else (store == "MARKET")
            pane(g, x-.11, y+off, 6.38, .83, 1.08, centre_lit if i == 1 else not centre_lit)
        for s in (-1,1):
            a = y+s*2.31
            # Slatted storm shutters and tie-backs flank the upper windows.
            m = "harbor" if ferry else "oak"
            g.box(m, (x-.109,a,6.38), (.08,.43,1.28), .009)
            for i in range(8):
                g.box(m, (x-.162,a,5.97+.12*i), (.069,.352,.089), 0, (0,-.32,0), True)
            for h in (5.85,6.91):
                g.box("iron", (x-.192,a,h), (.037,.48,.049), 0)
            if ferry:
                g.box("cedar", (x-.373,y+s*1.44,5.829), (.304,1.073,.231))
                for i in range(32):
                    root = Vector((x-.39, y+s*1.44+g.rng.uniform(-.445,.445), 5.93))
                    leaf = Vector((g.rng.uniform(-.19,.077),g.rng.uniform(-.096,.096),g.rng.uniform(.079,.25)))
                    mid = root+.58*leaf
                    g.part(g.rng.choice(("pine","fir","tips")),
                           [root,mid+Vector((-.045,0,.018)),mid+Vector((0,.042,0)),
                            mid+Vector((.046,-.03,0)),root+leaf],
                           [(0,1,2),(0,2,3),(0,3,1),(4,2,1),(4,3,2),(4,1,3)])
        g.box("oak", (x-.103, y, 4.372), (.173,5.53,.118), 0)
    else:
        g.box("oak", (x - .095, y, 2.72), (.14, 1.24, 2.44))
        g.box("slate", (x - .18, y, 3.99), (.47, 1.6, .16))
        for s in (-1, 1):
            pane(g, x - .1, y + s * .28 * w, 3.06, .79, 1.2, s == 1)
        if h > 4.2:
            pane(g, x - .1, y, eave - .31, .92, 1.34, True)


def canopy(g, x, y, market):
    # Cloth follows a shallow catenary from the wall to the front roller.
    paint = "vermilion" if market else "jade"
    g.pipe("iron", (x-1.65,y-2.67,3.926), (x-1.65,y+2.67,3.926), .061)
    for i in range(13):
        a = y+(i-6)*.4
        m = paint if i%2 == 0 or not market else "linen"
        verts, faces = [], []
        for j in range(7):
            t = j/6
            h = 4.377-.436*t-.097*sin(t*pi)
            verts.extend((x-.07-1.634*t, a+u, h+v)
                         for u,v in [(-.2,0),(.2,0),(.2,-.03),(-.2,-.03)])
            if j:
                for k in (0,1,2,3):
                    l, b = (k+1)%4, 4*j
                    faces.append((b-4+k,b-4+l,b+l,b+k))
        g.part(m, verts, faces, variation=g.rng.randint(-1,1))
        if market:
            # Scalloped spun edge, visible on both faces at steep camera angles.
            lip = [(x-1.708,a+.2*cos(pi*j/8),3.824-.126*sin(pi*j/8)) for j in range(9)]
            pts = [(x-1.708,a+.2,3.955), *lip, (x-1.708,a-.2,3.955)]
            n = len(pts)
            back = [(px+.018,py,pz) for px,py,pz in pts]
            g.part(m, pts+back, [tuple(range(n)),tuple(reversed(range(n,n*2)))] +
                   [(k,n+k,n+(k+1)%n,(k+1)%n) for k in range(n)])
        else:
            g.box(m, (x-1.69,a,3.83), (.041,.4,.22), 0, weather=True)
            g.box("linen", (x-1.712,a,3.765), (.018,.4,.036), 0)


def counter_stock(g, x, y, market):
    if market:
        # An enamel shop scale and a bed of ice with tapered silver fish.
        g.box("diesel", (x,y+1.44,2.599), (.43,.64,.118))
        g.post("jade", x,y+1.44,2.63,.46,.21,.133)
        gauge(g, x-.16,y+1.44,2.856,.232,2.42)
        g.post("steel", x,y+1.44,3.087,.088,.132,.296,16)
        g.box("tin", (x,y-1.32,2.597), (.637,1.313,.129))
        g.box("frost", (x,y-1.32,2.657), (.606,1.271,.045))
        for i in range(3):
            px, py, z = x-.188+.187*i, y-1.32, 2.749
            for s in (-1,1):
                b = py+s*.304
                g.pipe("sardine", (px,b-s*.29,z), (px,b-s*.13,z), .025, 10, .082)
                g.pipe("sardine", (px,b-s*.13,z), (px,b+s*.149,z), .082, 10, .021)
                g.pipe("tin", (px,b+s*.137,z), (px,b+s*.249,z), .021, 7, .082)
                g.pipe("ink", (px-.05,b-s*.196,z+.024), (px-.066,b-s*.196,z+.024), .016, 8)
    else:
        # Braided line spools and a bench vice at the outfitter.
        for i, m in enumerate(("rope", "vermilion", "rope")):
            b = y-1.79+.384*i
            g.post(m, x,b,2.57,.225+i*.036,.137)
            for h in (2.54, 2.784+i*.036):
                g.post("tin", x,b,h,.041,.17,n=16)
            g.post("ink",x,b,h+.04,.014,.065)
        b = y+1.54
        g.post("iron", x,b,2.54,.091,.27)
        g.box("diesel", (x,b,2.72), (.28,.583,.208), .029)
        for t in (-1,1):
            g.box("diesel", (x,b+.162*t,2.866), (.271,.142,.201), .026)
            g.box("steel", (x,b+.142*t,2.978), (.352,.135,.065), .009)
        g.pipe("iron", (x,b-.302,2.72), (x,b-.41,2.72), .078)
        g.pipe("steel", (x,b-.41,2.573), (x,b-.41,2.941), .024)


def storefront(g, x, y, w, store):
    market = store == "MARKET"
    canopy(g,x,y,market)
    counter_stock(g,x-.642,y,market)
    g.box("ink", (x - .104, y, 2.98), (.18, 4.48, 2.72))
    for s in (-1, 1):
        g.box("oak", (x - .48, y + s * 2.19, 2.809), (.16, .18, 2.618))
        g.spar("brass", (x-.49, y+s*2.19,3.47), (x-1.655, y+s*2.19,3.92), .061)
        g.box("oak", (x - .24, y + s * 1.63, 3.22), (.18, .94, 1.5))
        for i in range(2):
            g.box("rail", (x - .37, y + s * 1.63, 2.61 + i * .47), (.29, .99, .062))
            for j in range(3):
                a,b,h = x-.39,y+s*1.63+(j-1)*.28,2.64+i*.47
                if market:
                    r = g.rng.uniform(.074,.101)
                    height = g.rng.uniform(.164,.281)
                    g.post(g.rng.choice(("glass","jade","copper","brick")),a,b,h,height,r)
                    g.post("cream",a,b,h+.045,.084,r+.004)
                    g.post("brass",a,b,h+height,.036,r+.007)
                else:
                    g.post("iron",a,b,h,.163,.096)
                    g.post("rope" if j%2 else "flame",a,b,h+.024,.108,.108)
                    g.post("tin",a,b,h+.163,.051,.058)
        g.box("iron", (x - .33, y + s * (w / 2 - .49), 3.17), (.56, .18, .095))
        lamp(g, x - .49, y + s * (w / 2 - .49), 3.19)
    # Slatted service hatch and brass-edged fascia.
    g.box("harbor", (x - .47, y, 1.96), (.82, 4.45, .92))
    for i in range(17):
        g.box("oak", (x - .89, y - 2.08 + .26 * i, 1.96), (.07, .246, .89), .006, weather=True)
    g.box("rail", (x - .53, y, 2.47), (1.03, 4.66, .13), .023)
    for h in (1.565,2.31):
        g.box("cedar", (x-.95,y,h), (.084,4.547,.113))
    for off in (-2.194,-1.086,1.086,2.194):
        g.box("cedar", (x-.947,y+off,1.95), (.08,.106,.871))
        for h in (1.565,2.31):
            g.pipe("brass", (x-.987,y+off,h), (x-1.02,y+off,h), .028, 8)
    g.box("brass", (x - .16, y, 5.03), (.26, 4.9, 1.12), .033)
    g.box("ink", (x - .315, y, 5.03), (.096, 4.77, .989), .02)
    g.letters(store, x - .367, y, 5.03, 3.69 if market else 2.67)
    for s in (-1, 1):
        g.pipe("brass", (x - .39, y + s * 2.14, 5.03), (x - .42, y + s * 2.14, 5.03), .092)


def barrel(g, x, y, z):
    g.post("oak", x, y, z, .47, .339, .395, 16)
    g.post("oak", x, y, z + .47, .46, .395, .34, 16)
    for h, r in [(.04, .36), (.25, .383), (.68, .383), (.9, .355)]:
        g.post("iron", x, y, z + h, .044, r)
    g.post("brass", x + .14, y - .08, z + .93, .032, .051)


def crane(g, x, y, base, steel=False):
    m = "gold" if steel else "oak"
    z = base + 8
    g.post("iron", x, y, base, 1.21, .87, .63)
    g.post("tin", x, y, base + 1.21, .27, .69)
    g.post("iron", x, y, base+1.48, .23, .62)
    g.post(m, x, y, z+1.91, .24, .39)
    for s in (-1, 1):
        g.spar(m, (x, y + s * .51, base + 1.45), (x, y + s * .21, z + 2), .25, .02)
        g.spar(m, (x + .64, y + s * .21, base + 1.1), (x, y + s * .21, z), .23)
        # Taper the lattice jib down to the two cheek plates at the sheave.
        def chord(i, upper):
            t = i / 10
            return (x+1.46-7.46*t, y+s*.25, z-1+2.2*t + upper*(.76-.52*t))

        for level in (0, 1):
            g.spar(m, chord(0, level), chord(10, level), .16, .011)
        for i in range(10):
            g.spar(m, chord(i, i%2), chord(i+1, 1-i%2), .085)
        g.wire("iron", (x - 6, y + s * .2, z + 1.36), (x, y + s * .21, z + 2.15), .14, .032)
        g.spar("tin", (x - 3, y + s * .24, z + .32), (x, y + s * .31, z - 3.86), .133)
    for i in range(9):
        sign = 1 if i%2 else -1
        g.spar(m, (x, y-sign*(.49-i*.024), base+1.7+i*.88),
               (x, y+sign*(.466-i*.024), base+2.58+i*.88), .098)
    g.box("iron", (x + 1.3, y, z - 1.25), (1, 1.38, .94))
    for i in range(3):
        g.box("tin", (x+1.45, y, z-1.57+i*.29), (.94, 1.47, .086), 0)
    if steel:
        g.box("gold", (x-.1,y+.79,z-1.42), (1.69,1.11,1.82), .045)
        g.box("iron", (x-.1,y+.79,z-.465), (1.85,1.23,.147))
        g.box("glass", (x-.97,y+.79,z-1.06), (.071,.91,.85))
        g.box("glass", (x-.1,y+1.37,z-1.06), (1.42,.065,.85))
        g.box("iron", (x-.1,y+1.41,z-1.06), (.059,.058,.87), 0)
    g.pipe("brass", (x - 6, y - .34, z + 1.2), (x - 6, y + .34, z + 1.2), .24)
    for s in (-1, 1):
        g.pipe("tar", (x-6+s*.213,y,z+1.2), (x-6+s*.13,y,z-3.2), .033)
        g.pipe("iron", (x-6,y+s*.32,z+1.2), (x-6,y+s*.41,z+1.2), .12)
    g.box("gold", (x-6,y,z-3.21), (.43,.33,.56), .033)
    for h in (-3.33, -3.12):
        g.box("gasket", (x-6,y,z+h), (.44,.345,.075), 0)
    g.hose("iron", [(x-6+u,y,z+v) for u,v in [(0,-3.4),(0,-3.57),(.15,-3.71),
            (.156,-3.84),(.06,-3.936),(-.115,-3.936),(-.201,-3.82),(-.225,-3.69)]], .059)
    lamp(g, x, y, z + 2.15)


def lighthouse(g, x, y):
    g.post("shale", x, y, 1.5, 1.1, 2.34, 2.17, 20)
    for i, swatch in enumerate(["cream", "brick", "cream", "brick", "cream"]):
        g.post(swatch, x, y, 2.6 + i * 2.35, 2.35, 2.08 - i * .144, 1.936 - i * .144, 20)
        g.post("slate", x, y, 2.6 + i * 2.35, .066, 2.11 - i * .144, n=20)
        if i % 2 == 0:
            pane(g, x - 2 + .144 * i, y, 3.9 + i * 2.35, .47, .74, True)
    g.post("iron", x, y, 14.35, .48, 1.38, 2.06, 20)
    g.post("cream", x, y, 14.83, .21, 2.12, n=20)
    g.post("lamp", x, y, 15.04, 1.67, 1.01)
    g.post("copper", x, y, 16.71, 1.03, 1.7, .18)
    for r, h in [(1.92, .96), (1.1, 1.73)]:
        for i in range(12):
            a = tau * i / 12
            g.post("iron", x + r * cos(a), y + r * sin(a), 15, h, .045, n=6)
        g.ring("iron", (x, y, 15 + h), (0, 0, 1), r, .06, 12)
    g.post("brass", x, y, 17.74, 1.54, .061)
    g.post("signal", x, y, 19.28, .22, .105)


def passage(g, gloam):
    # Side windows face the central alley, overlooking the post office or ferry office.
    left, right = (1.85, 1.75) if gloam else (1.66, 1.915)
    for s, y in [(-1, -left), (1, right)]:
        for i in range(2):
            x = 10 + i * 2.46
            g.box("iron", (x, y, 3.32), (1.43, .18, 1.59))
            g.box("window" if i == 0 else "glass", (x, y - s * .107, 3.32), (1.27, .046, 1.42))
            for t in (-1, 0, 1):
                g.box("cream", (x + .644 * t, y - s * .15, 3.32), (.057, .06, 1.54))
                g.box("cream", (x, y - s * .15, 3.32 + t * .71), (1.34, .06, .052))
            g.box("rail", (x, y - s * .081, 2.53), (1.55, .27, .108))
    x, y = (15, -.8) if gloam else (16, 0)
    g.box("harbor", (x - .186, y, 2.72), (.04, 1.12, 2.31))
    for s in (-1, 1):
        g.box("rail", (x - .23, y + s * .537, 2.72), (.06, .079, 2.3))
        g.box("rail", (x - .23, y, 2.72 + s * 1.109), (.06, 1.14, .079))
        g.box("iron", (x - .39, y + s * .87, 3.29), (.68, .14, .08))
        lamp(g, x - .58, y + s * .87, 3.32)
    g.box("ink", (x - .235, y, 3.21), (.04, .92, .51))
    g.letters("FERRY" if gloam else "POST", x - .26, y, 3.21, .72)
    g.pipe("brass", (x - .2, y + .36, 2.62), (x - .36, y + .36, 2.62), .075)
    g.box("brass", (x - .24, y, 2.1), (.07, .58, .16))
    g.box("ink", (x - .28, y, 2.1), (.019, .46, .054), 0)
    for i in range(5):
        g.box("brass", (x - .27, y - .46 + i * .23, 1.76), (.052, .021, .071), 0)


def town(g, gloam):
    deck(g, False)
    if gloam:
        house(g, 8, -5, 6.3, 6.9, 5.96, "jade", "slate", "MARKET", .74)
        house(g, 8, 5, 6.5, 6.2, 6.52, "slate", "copper", "GEAR", .47)
        lighthouse(g, 4.85, 13.05)
        g.post("shale", 4.85, 13.05, -1.5, 3, 2.9, 2.54, 20)
        house(g, 17, -8, 5.4, 6, 4.6, "brick", "iron")
        house(g, 16, 6, 6.8, 7, 8.19, "harbor", "tin", steep=.74)
        house(g, 15, -.8, 5, 6, 5, "cream", "jade")
    else:
        house(g, 8, -5, 6.68, 6.84, 6.47, "harbor", "brick", "MARKET", .47)
        house(g, 8, 5, 6.17, 7, 5.9, "brick", "slate", "GEAR", .69)
        house(g, 16, -7, 6.2, 7, 7.6, "oak", "slate", steep=.44)
        house(g, 17, 7.38, 6, 6, 4, "harbor", "copper")
        house(g, 16, 0, 6, 7, 5.7, "brick", "tin")
        crane(g, 7.4, -11.1, 1.5)
        for y in (6, 8.6):
            for x in (17.2, 19.8):
                g.box("iron", (x, y, 6.5), (.22, .22, 10))
            for s in (-1, 1):
                g.spar("tin", (18.5 - s * 1.3, y, 7), (18.5 + s * 1.3, y, 11.5), .16)
        g.post("oak", 18.5, 7.3, 11.5, 3, 2.1, n=20)
        for h in (11.55, 12.12, 13.84, 14.3):
            g.post("iron", 18.5, 7.3, h, .12, 2.14, n=20)
        g.post("tin", 18.5, 7.3, 14.5, 1.3, 2.39, .14, 20)
    passage(g, gloam)
    # Tide clock above the passage and a hanging port name down the dock axis.
    g.pipe("brass", (7.84, 5, 7.95), (7.7, 5, 7.95), .525, 24)
    g.pipe("linen", (7.7, 5, 7.95), (7.67, 5, 7.95), .444, 24)
    for y, z in [(4.8, 8.23), (5.29, 8.05)]:
        g.spar("ink", (7.654, 5, 7.95), (7.654, y, z), .044)
    for i in range(12):
        a = i*tau/12
        g.spar("ink", (7.66,5+.352*cos(a),7.95+.352*sin(a)),
               (7.66,5+.417*cos(a),7.95+.417*sin(a)), .027)
    g.pipe("brass", (7.661,5,7.95), (7.599,5,7.95), .051)
    g.box("oak", (8.6, 0, 5.6), (.21, 4.4, .16))
    g.box("harbor", (8.61, 0, 4.81), (.19, 3.22, .72))
    g.letters("GLOAM" if gloam else "BRINDLE", 8.5, 0, 4.8, 2.28)
    for s in (-1, 1):
        g.post("brass", 8.6, s * 1.27, 5.14, .47, .041)
        g.post("tar", 1.6, s * 10.9, 1.5, 5.62, .138)
        lamp(g, 1.6, s * 10.9, 7.12)
        g.wire("tar", (1.6, s * 10.9, 6.95), (8, s * 8, 7.01), .64, bulbs=True)
        if not gloam or s == -1:
            for i in range(1 if s < 0 else 2):
                barrel(g, 4.6+i, 10.84*s, 1.5)
            for i in range(4):
                g.ring("rope", (4.6,10.84*s,2.46+i*.051), (0,0,1), .254-.018*i, .032, 14)
        for i in range(2):
            lobster_pot(g, 8.26 + i * 1.19, 9.18 * s, 1.5)
        lobster_pot(g, 8.98, 9.18 * s, 2.285)
        barrel(g, 7.72, 2.14 * s, 1.5)
        # Painted curbs mark the clear area in front of the service counters.
        g.box("linen", (6.19, 5 * s, 1.505), (.055, 4.3, .01), 0)
        g.box("brass", (6.33, 5 * s, 1.505), (.084, 4.3, .01), 0)
    g.wire("tar", (1.6, -10.9, 6.97), (1.6, 10.9, 6.97), .57, bulbs=True)
    # A life ring and rods by the outfitter.
    g.ring("vermilion", (7.71, 7.61, 2.51), (1, 0, 0), .361, .097)
    for sign in (-1,1):
        g.pipe("linen", (7.71,7.61+.361*sign,2.438), (7.71,7.61+.361*sign,2.582), .105)
        g.pipe("linen", (7.71,7.538,2.51+.361*sign), (7.71,7.682,2.51+.361*sign), .105)
    for i in range(5):
        g.pipe("oak", (7.72, 2.13, 2.42), (7.55, 1.49 + i * .266, 3.91 + .21 * (i % 2)), .024, 6)


def derrick(g):
    def corners(i):
        r = 4.26 - i * .489
        return [(15 + r * x, r * y, 7.5 + 3.56 * i)
                for x, y in [(-1, -1), (-1, 1), (1, 1), (1, -1)]]

    for level in range(7):
        a, b = corners(level), corners(level + 1)
        color = "cream" if level % 3 else "vermilion"
        for j in range(4):
            k = (j + 1) % 4
            g.spar(color, a[j], b[j], .42, .02)
            g.spar("ink", a[j], b[k], .192)
            g.spar("harbor", a[k], b[j], .192)
            g.spar(color, b[j], b[k], .27)
        if level in (1, 4, 6):
            w = 2 * (b[1][1] + .84)
            h = b[0][2]
            g.box("gold", (15, 0, h), (w, w, .29))
            for s in (-1, 1):
                g.box("gold", (15 + s * w / 2, 0, h + 1), (.083, w, .089))
                g.box("gold", (15, s * w / 2, h + 1), (w, .083, .089))
                for t in (-.5, 0, .5):
                    g.post("iron", 15 + s * w / 2, w * t, h, 1, .042)
                    g.post("iron", 15 + w * t, s * w / 2, h, 1, .042)
    g.post("iron", 15, 0, 7.4, 25.07, .42)
    g.post("cream", 15, 0, 32.56, 1.53, .68, .4)
    g.post("signal", 15, 0, 34.09, .74, .39)
    g.post("iron", 15, 0, 34.83, .12, .47)


def gauge(g, x, y, z, r, angle):
    for dx, length, radius, mat in [(0,.048,r,"iron"), (.046,.018,r*.91,"zinc"), (.062,.009,r*.78,"linen")]:
        g.pipe(mat, (x-dx,y,z), (x-dx-length,y,z), radius, 18)
    for i in range(7):
        a = -.57+i*.71
        g.spar("brick" if not i else "ink", (x-.076,y+.49*r*cos(a),z+.49*r*sin(a)),
               (x-.076,y+.71*r*cos(a),z+.71*r*sin(a)), .012)
    g.spar("gasket", (x-.08,y,z), (x-.08,y+.58*r*cos(angle),z+.58*r*sin(angle)), .018)


def handwheel(g, x, y, z, r):
    g.ring("vermilion", (x,y,z), (1,0,0), r, r*.127, 24)
    g.pipe("iron", (x+.19,y,z), (x-.027,y,z), .29*r, 12)
    g.pipe("brass", (x-.026,y,z), (x-.05,y,z), .177*r, 6)
    for i in range(4):
        a = i*tau/4 + .39
        g.pipe("flame", (x+.055,y,z), (x,y+r*cos(a),z+r*sin(a)), .093*r, 7)


def winch(g):
    # Anchored skid, swept bearing supports and bolted end plates.
    g.box("iron", (6.61, 0, 1.615), (1.44, 2.86, .23), .024)
    g.box("tin", (6.61, 0, 1.736), (1.47, 2.91, .054), .011)
    for s in (-1, 1):
        g.box("gasket", (5.89,.991*s,1.618), (.023,.75,.122), 0)
        for i in range(4):
            g.box("gold", (5.87,s*(.723+i*.18),1.616), (.018,.09,.12), 0, (.43,0,0))
        for y in (.73, 1.29):
            g.post("iron", 6.03, s*y, 1.76, .023, .082)
            g.post("zinc", 6.03, s*y, 1.78, .062, .058, n=6)
        g.spar("gold", (6.22,1.218*s,1.78), (6.63,1.218*s,2.66), .191, .019)
        g.spar("gold", (7.19,1.218*s,1.78), (6.84,1.218*s,2.66), .191, .019)
        for a,b,r,m in [(.975,1.055,.668,"tin"),(1.055,1.085,.623,"iron"),(1.085,1.32,.368,"gold"),
                         (1.32,1.39,.289,"iron"),(1.39,1.45,.185,"steel")]:
            g.pipe(m, (6.73,s*a,2.47), (6.73,s*b,2.47), r, 28)
        for i in range(8):
            a = i*tau/8
            x,z = 6.73+.491*cos(a), 2.47+.491*sin(a)
            g.pipe("zinc", (x,1.083*s,z), (x,1.114*s,z), .039, 6)
    g.pipe("iron", (6.73,-1,2.47), (6.73,1,2.47), .467, 32)
    # One continuous cable winding, with a live lead to the overhead fairlead.
    g.hose("steel", [(6.73+.493*cos(i*tau/22), -.96+i*.08/22, 2.47+.493*sin(i*tau/22))
                     for i in range(24*22+1)], .039, 6)
    g.pipe("steel", (6.31,.2,2.73), (8.57,.2,6.21), .045)
    g.pipe("iron", (8.57,-.06,6.18), (8.57,.46,6.18), .27, 20)
    for y in (0,.4):
        g.box("gold", (8.57,y,6.27), (.48,.07,.61), .022)
    # Hydraulic drive and return hoses sit inside the original collision envelope.
    g.pipe("diesel", (6.73,-1.28,2.47), (6.73,-1.51,2.47), .32, 24)
    for j in range(4):
        y = -1.36-.045*j
        g.pipe("tin", (6.73,y,2.47), (6.73,y-.021,2.47), .337, 24)
    for s in (-1,1):
        g.hose("gasket", [(6.54,s*1.35,2.43), (6.21,s*1.34,2.36), (6.07,s*1.27,2.07),
                         (6.03,s*1.11,1.91), (6.03,s*.87,1.88), (6.08,s*.53,2.03)], .046)
        g.pipe("brass", (6.056,.59*s,2.015), (6.056,.715*s,1.969), .078, 8)
    g.box("gold", (6.13, 0, 2.25), (.46, 1.19, 1.22), .043)
    g.box("plate", (5.896,0,2.262), (.034,1.12,1.071), .012)
    g.box("gold", (5.988,0,2.855), (.467,1.265,.075), .023)
    g.box("ink", (5.87, 0, 2.5), (.17, 1.09, .58), .02)
    g.letters("WINCH", 5.78, 0, 2.62, .82, "screen")
    for i in range(5):
        y = -.36+i*.18
        g.pipe("zinc", (5.79,y,2.39), (5.752,y,2.39), .063, 12)
        g.pipe("screen" if i < 3 else "signal", (5.752,y,2.39), (5.732,y,2.39), .04)
    for s in (-1,1):
        gauge(g, 5.878, .375*s, 2.008, .139, 1.9+.84*s)
    g.pipe("iron", (5.62,0,2.034), (6.12,0,2.034), .077)
    handwheel(g, 5.62, 0, 2.034, .222)
    g.pipe("gasket", (5.62,.211,2.119), (5.51,.211,2.119), .037)


def service_deck(g):
    # Front X braces have rolled flanges, an intersection plate and splice bolts.
    for sign in (-1,1):
        angle = sign*atan2(5,20)
        for h in (-.211,.211):
            g.box("tin", (9,-h*sin(angle),4.3+h*cos(angle)), (.414,hypot(5,20),.066),
                  .008, (angle,0,0))
        g.box("plate", (9,0,4.3), (.107,hypot(5,20),.379), 0, (angle,0,0))
        for y in (3.17, 7.64, -3.17, -7.64):
            z = 4.3+.25*sign*y
            g.box("iron", (8.89,y,z), (.157,.19,.393), 0, (angle,0,0))
            for off in (-.094,.094):
                g.pipe("zinc", (8.814,y,z+off), (8.774,y,z+off), .041, 6)
    g.box("iron", (8.73,0,4.3), (.144,1.46,.95), .033)
    for y in (-.57, -.22, .22, .57):
        for z in (4.01,4.59):
            g.pipe("zinc", (8.67,y,z), (8.606,y,z), .062, 6)
    # Pipe rack underneath the production deck and a suspended cable tray.
    for i in range(10):
        x = 8.04+i*1.66
        g.box("iron", (x,0,6.265), (.12,24.29,.36), 0)
        g.box("plate", (x,0,6.09), (.33,24.29,.067), 0)
    for s in (-1,1):
        for z in (5.52,5.82):
            g.pipe("plate", (8.44,s*1.72,z), (8.44,s*9.55,z), .103)
        for i in range(5):
            g.box("iron", (8.44,s*(1.75+i*1.84),5.8), (.275,.104,.79), 0)
    # A pair of pressure vessels behind the central winch.
    for y, height in [(-2.6,2.63), (2.6,3.16)]:
        g.post("diesel", 14.1, y, 1.5, height, .76, n=20)
        g.post("tin", 14.1, y, 1.5+height, .26, .76, .32, 20)
        g.post("plate", 14.1, y, 1.76+height, .49, .19)
        for h in (1.51, 1.27+height):
            g.post("tin", 14.1, y, h, .115, .805, n=20)
        g.pipe("brass", (13.56,y,2.7), (13.11,y,2.7), .11)
        handwheel(g, 13.08, y, 2.7, .24)
        g.hose("steel", [(14.1,y,2.16+height),(14.1,y,2.35+height),
                         (14.22,y,2.5+height),(14.43,y,2.55+height),(22,y,2.55+height)], .14)
    # Drums with rolled chimes on a spill pallet, opposite a pump manifold.
    g.box("iron", (7.64,-5.13,1.572), (1.05,2.36,.144))
    for i, m in enumerate(("flame", "diesel", "oxide")):
        x, y = 7.64 + g.rng.uniform(-.095,.095), -4.42-.714*i
        g.post(m, x,y,1.64,.912,.302,n=20)
        for h in (1.643,1.913,2.251,2.537):
            g.post("tin" if h in (1.643,2.537) else m, x,y,h,.036,.321,n=20)
        g.post("brass", x-.174,y+.075,2.55,.043,.049,n=6)
        g.post("cream", x,y,2.094,.073,.305,n=20)
    g.box("iron", (7.72,6.15,1.58), (1.35,2.265,.16))
    g.box("diesel", (7.93,6.15,2.24), (.824,2.075,1.21), .05)
    for i in range(3):
        y = 5.48 + .67*i
        g.post("tin", 7.9,y,2.82,.231,.18)
        g.hose("steel", [(7.9,y,3.023),(7.9,y,3.29),(7.78,y,3.432),
                         (7.55,y,3.432),(7.4,y,3.29),(7.4,y,1.66)], .103)
        for h in (1.76,2.67):
            g.post("brass", 7.4,y,h,.097,.157)
        g.pipe("tin", (7.427,y,2.31), (7.13,y,2.31), .115)
        handwheel(g, 7.115, y, 2.31, .203)
        gauge(g, 7.31, y, 2.962, .147, .8+1.05*i)


def rig(g):
    deck(g, True)
    winch(g)
    service_deck(g)
    # A two-storey jacket, separate maintenance deck and production floor.
    for x in (9, 22):
        for y in (-10, 10):
            g.post("gold", x, y, -6, 13.2, .98, n=24)
            for h in (-.23, 1.5, 6.37):
                g.post("ink", x, y, h, .51, 1.071, n=24)
                g.post("tin", x, y, h+.462, .101, 1.131, n=24)
            g.post("oxide", x, y, 2.01, .197, 1.019, .98, 24)
            for i in range(12):
                a = i*tau/12
                g.post("steel", x+1.052*cos(a), y+1.052*sin(a), 2.051, .102, .052, n=6)
            g.spar("cream", (x, y, 1.8), (31 - x, y, 6.8), .42)
            if x == 22:
                g.spar("iron", (x, y, 1.8), (x, -y, 6.8), .46)
    g.box("ink", (15.5, 0, 6.86), (16, 25, .92), .045)
    g.box("cream", (15.5, 0, 7.38), (16.39, 25.46, .25))
    for s in (-1, 1):
        for i in range(8):
            g.box("gold", (1.25 + i * 1.12, 2 * s, 1.512), (.69, .16, .02), 0)
        for h in (7.96, 8.52):
            g.box("gold", (15.5, s * 12.5, h), (16, .079, .083))
            g.box("gold", (15.5 + s * 8, 0, h), (.079, 25, .083))
        for i in range(13):
            g.post("gold", 15.5 + s * 8, i * 2 - 12, 7.5, 1.07, .053, n=6)
        for i in range(9):
            g.post("gold", 7.5 + i * 2, s * 12.5, 7.5, 1.07, .053, n=6)
        for i in range(3):
            x, y = 11 + 1.33 * i, s * 6.8
            g.post("tin", x, y, 1.5, 5, .32)
            for h in (2, 3.4, 5.1):
                g.post("gold", x, y, h, .24, .362)
            g.pipe("gold", (x, y, 3.46), (x, s * 3, 3.46), .22)
        g.pipe("tin", (10.73,s*3,3.46), (14.1,s*3,3.46), .24)
        g.post("iron", 3, s * 10.9, 1.5, 4, .14)
        lamp(g, 3, s * 10.9, 5.5)
    derrick(g)
    crane(g, 11.19, 9.8, 7.51, True)
    g.box("cream", (12.68, -8.31, 9.39), (7.52, 6.35, 3.76), .047)
    g.box("ink", (12.68, -8.31, 11.31), (7.89, 6.71, .34))
    for i in range(4):
        pane(g, 8.86, -10.57 + 1.5 * i, 9.84, 1.06, .92, i == 1)
    g.letters("PLATFORM  07", 8.91, -8.31, 8.81, 4.87, "ink")
    # Maintenance ladder, protective hoops and a run of return pipes.
    for y in (3.67, 4.31):
        g.post("gold", 8, y, 1.5, 7.42, .059)
        g.box("iron", (8,y,1.558), (.41,.187,.116))
    for a in (pi*.62, pi*.81, pi, pi*1.19, pi*1.38):
        g.post("gold", 7.59+.549*cos(a), 4+.549*sin(a), 4.24, 2.56, .024, n=6)
    for i in range(21):
        z = 1.76 + i * .279
        g.pipe("steel", (8, 3.67, z), (8, 4.31, z), .033, 8)
        if i > 6 and i % 3 == 0:
            g.ring("gold", (7.59, 4, z), (0, 0, 1), .549, .033, 12)
    for j in range(3):
        y = -4.4 - .52 * j
        x = 11+j*1.33
        g.hose("copper", [(21.42,y,5.82),(8.64,y,5.82),(8.41,y,5.766),(8.25,y,5.6),
                          (8.19,y,5.37),(8.19,y,4.503),(8.25,y,4.27),(8.41,y,4.11),
                          (8.64,y,4.05),(x-.419,y,4.05),(x-.117,y-.117,4.05),
                          (x,y-.419,4.05),(x,-6.8,4.05)], .211, 14)
        for h in (4.55, 5.21):
            g.post("iron", 8.19,y,h,.11,.253,n=16)
            g.post("steel", 8.19,y,h+.11,.035,.245,n=16)
    for y in (-10.72, -9.3):
        g.post("tin", 14, y, 11.4, 5.4, .43)
        for h in (13.3, 15.2, 16.56):
            g.post("brick", 14, y, h, .35, .47)
        g.post("gasket", 14,y,16.91,.107,.391)
    g.post("iron", 10.41,-6.46,11.47,3.34,.079)
    for i in range(3):
        g.pipe("steel", (10.41,-7.19+i*.13,13.71+i*.39), (10.41,-5.73-i*.13,13.71+i*.39), .043)
    for y in (-8, 8):
        g.post("cream", 20, y, 7.51, 5.8, 2.7, n=24)
        g.post("tin", 20, y, 13.31, .87, 2.78, .62, 24)
        for h in (8.2, 12.56):
            g.post("vermilion", 20, y, h, .48, 2.72, n=24)
    for i in range(4):
        for s in (-1, 1):
            y = s * (4.74 + i * 1.85)
            g.box("iron", (7.38, y, 6.59), (.45, 1.14, .49))
            g.box("lamp", (7.14, y, 6.59), (.065, 1, .37))


def pine(g):
    g.post("cedar", 0, 0, 0, 9.94, .203, .021, 8)
    # Offset branch fans, long needles at their tips and broken, declining skirts.
    for tier in range(11):
        h = 1.36 + tier * .76
        for i in range(7):
            a = i * tau / 7 + tier * 1.26 + g.rng.uniform(-.14, .14)
            axis = Vector((cos(a), sin(a), 0))
            side = Vector((-sin(a), cos(a), 0))
            root = Vector((0, 0, h + g.rng.uniform(-.18, .18)))
            length = (2.02 - tier * .153) * g.rng.uniform(.81, 1.18)
            tip = root + axis * length - Vector((0, 0, .34 * length))
            verts = [root + Vector((0, 0, .59)), root, tip]
            for s in (-1, 1):
                verts.extend([root.lerp(tip, .45) + side * s * length * .34,
                              root.lerp(tip, .79) + side * s * length * .24 - Vector((0, 0, .27))])
            g.part(g.rng.choice(("pine", "pine", "fir", "tips")), verts,
                   [(0, 3, 4), (0, 4, 2), (0, 2, 6), (0, 6, 5),
                    (1, 4, 3), (1, 2, 4), (1, 6, 2), (1, 5, 6), (0, 1, 3), (0, 5, 1)],
                   variation=g.rng.randint(-2, 2))
    g.post("pine", 0, 0, 9.01, 1.02, .433, .012, 7)


def rock(g):
    # Layered slabs with a shared fracture direction and sun-bleached crests.
    for x, y, size in [(0, 0, 1.65), (1.21, .28, .74), (-1.18, -.42, .83), (.3, -1.14, .62)]:
        points = []
        n = 9
        for z, radius in [(-.6, .9), (.06, 1), (.59, .82), (.82, .54)]:
            for i in range(n):
                angle = tau * i / n
                r = radius * size * g.rng.uniform(.88, 1.08)
                points.append((x + r * cos(angle) + size * .14 * z, y + r * sin(angle) * .88,
                               size * (z + .108 * cos(angle) + g.rng.uniform(-.05, .05))))
        for j in range(3):
            faces = []
            for i in range(n):
                a, b = i, (i + 1) % n
                faces.extend([(a, b, a + n), (b, b + n, a + n)])
            g.part("shale" if j == 0 else "granite", points[j * n:(j + 2) * n],
                   faces, variation=g.rng.randint(-2, 1))
        g.part("lichen", points[-n:], [tuple(range(n))])
        g.part("shale", points[:n], [tuple(reversed(range(n)))])


def build(name):
    g = Yard(name)
    if name in ("Brindle", "Gloam"):
        town(g, name == "Gloam")
    else:
        {"Rig": rig, "Pine": pine, "Rock": rock}[name](g)
    g.finish(name)
