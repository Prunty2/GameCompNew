"""FSHING shipyard. Call build(name) in an empty Blender scene, in metres.

Forward is X. The hull and channel mark pivot on the water plane. Mount both
boot meshes at the skipper's 0.86 m hip, with opposite pitch for each step.
"""
from math import cos, sin, pi, tau, sqrt
from random import Random

import bmesh
import bpy
from mathutils import Vector


def paint(name, hex_rgb, rough=.56, metal=0, emission=0):
    mat = bpy.data.materials.new(name)
    mat.use_nodes = True
    colour = tuple((v / 255) ** 2.2 for v in bytes.fromhex(hex_rgb)) + (1,)
    bsdf = next(n for n in mat.node_tree.nodes if n.type == "BSDF_PRINCIPLED")
    bsdf.inputs["Base Color"].default_value = colour
    bsdf.inputs["Roughness"].default_value = rough
    bsdf.inputs["Metallic"].default_value = metal
    if emission:
        bsdf.inputs["Emission Color"].default_value = colour
        bsdf.inputs["Emission Strength"].default_value = emission
    mat.diffuse_color = colour
    return mat


def mesh(name, points, faces, mat, bevel=0, smooth=False, slots=()):
    data = bpy.data.meshes.new(name)
    data.from_pydata(points, [], faces)
    bm = bmesh.new()
    bm.from_mesh(data)
    bmesh.ops.recalc_face_normals(bm, faces=list(bm.faces))
    bm.to_mesh(data)
    bm.free()
    for surface in mat if slots else [mat]:
        data.materials.append(surface)
    if slots:
        for face, slot in zip(data.polygons, slots, strict=True):
            face.material_index = slot
    for face in data.polygons:
        face.use_smooth = smooth or bool(bevel)
    obj = bpy.data.objects.new(name, data)
    bpy.context.collection.objects.link(obj)
    if bevel:
        edge = obj.modifiers.new("Worn corner", "BEVEL")
        edge.width = bevel
        edge.segments = 2
        edge.harden_normals = True
        weighted = obj.modifiers.new("Weighted planes", "WEIGHTED_NORMAL")
        weighted.keep_sharp = True
    return obj


def loft(name, rings, mat, bevel=0, smooth=False, face_paint=None, closed=False):
    n = len(rings[0])
    faces, slots = [], []
    if not closed:
        last = (len(rings) - 1) * n
        faces.extend([tuple(reversed(range(n))), tuple(range(last, last + n))])
        if face_paint:
            slots.extend([0, 0])
    for i in range(len(rings) - (not closed)):
        a, b = i * n, (i + 1) % len(rings) * n
        for j in range(n):
            k = (j + 1) % n
            faces.append((a + j, a + k, b + k, b + j))
            if face_paint:
                slots.append(face_paint(i, j))
    return mesh(name, [p for ring in rings for p in ring], faces, mat, bevel, smooth, slots)


def bar(name, a, b, width, height, mat, bevel=.009, round_sides=0):
    a, b = Vector(a), Vector(b)
    axis = (b - a).normalized()
    u = (Vector((0, 0, 1)) if abs(axis.z) < .99 else Vector((1, 0, 0))).cross(axis).normalized()
    v = axis.cross(u)
    corners = [(cos(tau * k / round_sides), sin(tau * k / round_sides))
               for k in range(round_sides)] if round_sides else [(-1,-1), (1,-1), (1,1), (-1,1)]
    rings = [[p + u * (x * width / 2) + v * (y * height / 2) for x, y in corners] for p in (a,b)]
    return loft(name, rings, mat, bevel)


def tube(a, b, r, mat, n=12, bevel=0):
    return bar("Turned stock", a, b, r*2, r*2, mat, bevel, n)


def box(pos, size, mat, bevel=.012, name="Joinery"):
    x, y, z = pos
    return bar(name, (x-size[0]/2, y, z), (x+size[0]/2, y, z), *size[1:], mat, bevel)


def round_body(name, levels, mat, n=20, smooth=True):
    # (z, x-radius, y-radius, optional x-centre, optional y-centre)
    rings = []
    for z, rx, ry, *shift in levels:
        x, y = (shift + [0, 0])[:2]
        rings.append([(x + rx*cos(k*tau/n), y + ry*sin(k*tau/n), z) for k in range(n)])
    return loft(name, rings, mat, smooth=smooth)


def oval(pos, size, mat, n=16, steps=8):
    x, y, z = pos
    a, b, c = size
    levels = []
    for i in range(steps+1):
        t = (i / steps - .5) * (pi - .045)
        levels.append((z + c*sin(t), a*cos(t), b*cos(t), x, y))
    return round_body("Oval", levels, mat, n)


def cord(points, radius, mat, n=7, closed=False, stripes=None):
    path = [Vector(p) for p in points]
    rings = []
    normal = None
    for i, p in enumerate(path):
        a = path[i-1] if i or closed else p
        b = path[(i+1) % len(path)] if i+1 < len(path) or closed else p
        tangent = (b-a).normalized()
        if normal is None:
            normal = Vector((0,0,1)) if abs(tangent.z) < .96 else Vector((1,0,0))
        normal = (normal - tangent * normal.dot(tangent)).normalized()
        cross = tangent.cross(normal)
        rings.append([p + radius*(normal*cos(tau*j/n) + cross*sin(tau*j/n)) for j in range(n)])
    return loft("Cord", rings, mat, smooth=True, closed=closed, face_paint=stripes)


def ring(pos, axis, radius, wire, mat, n=24, stripes=None):
    u, v = {"X": (1,2), "Y": (0,2), "Z": (0,1)}[axis]
    points = []
    for i in range(n):
        p = list(pos)
        p[u] += radius*cos(tau*i/n)
        p[v] += radius*sin(tau*i/n)
        points.append(p)
    return cord(points, wire, mat, closed=True, stripes=stripes)


def panel(name, outline, depth, mat, bevel=.008):
    return loft(name, [outline, [Vector(p)+Vector(depth) for p in outline]], mat, bevel)


def palette():
    return {
        "navy": paint("Petrol enamel", "184461", .36, .13),
        "dark": paint("Deep blue", "0d2939", .45, .15),
        "ivory": paint("Bone white", "efdfb9", .46),
        "cream": paint("Weathered ivory", "c9b791", .61),
        "iron": paint("Gunmetal", "3b4347", .38, .72),
        "brass": paint("Salt tarnished brass", "c48c46", .33, .73),
        "steel": paint("Galvanised fittings", "aebcbe", .23, .8),
        "black": paint("Rubber", "17212b", .79),
        "amber": paint("Oil lamp", "ffae41", .19, .04, 3.6),
        "orange": paint("Rescue vermilion", "ef521b", .36),
        "red": paint("Oxide primer", "9e402e", .7),
        "glass": paint("Marine glazing", "245164", .085, .46),
        "teak": paint("Dark teak", "774324", .56),
        "oak": paint("Oiled oak", "b17b44", .51),
        "rope": paint("Manila", "c59b68", .88),
    }


# Stations run from the broad transom through the fine rake of the stem.
# Each row gives deck X, half breadth, sheer and fore/aft shift at the keel.
STATIONS = [
    (-3.86, .95, 1.08, .44), (-3.78, 1.14, 1.065, .4),
    (-3.43, 1.27, 1.03, .32), (-2.7, 1.38, .98, .16),
    (-1.75, 1.45, .93, .07), (-.75, 1.49, .92, 0),
    (.18, 1.5, .96, -.03), (1.02, 1.445, 1.035, -.09),
    (1.83, 1.325, 1.15, -.15), (2.50, 1.11, 1.29, -.3),
    (3.04, .856, 1.43, -.48), (3.46, .58, 1.57, -.62),
    (3.82, .286, 1.71, -.78), (4.10, .045, 1.83, -.92),
]


def hull(p):
    # Lapstrake shoulders are modelled so they survive flat lighting.
    profile = [(0, 1), (.08, .994), (.22, .965), (.32, .947),
               (.46, .898), (.56, .85), (.62, .813), (.72, .723),
               (.84, .54), (.95, .30), (1, .08)]
    planks = [p["dark"], p["navy"], paint("Blue strake", "23546d", .45),
              paint("Salt faded blue", "295971", .48), p["cream"], p["red"], p["iron"]]
    colours = [0, 1, 2, 3, 1, 4, 5, 5, 6, 6]
    for side in (-1, 1):
        for j, colour in enumerate(colours):
            rings = []
            for x, breadth, top, shift in STATIONS:
                (d0, w0), (d1, w1) = profile[j:j+2]
                x0, x1 = x + shift*d0, x + shift*d1
                z0, z1 = top-(top+.7)*d0, top-(top+.7)*d1
                y0, y1 = side*breadth*w0, side*(breadth*w1+.018)
                rings.append([(x0,y0,z0), (x1,y1,z1-.004),
                              (x1,y1-side*.075,z1), (x0,y0-side*.075,z0)])
            loft("Riveted hull plank", rings, planks[colour], .006)
        for offset, height, inset, width, mat in [
            (-.06, .148, -.047, .204, p["ivory"]),
            (-.163, .035, -.038, .075, p["brass"]),
            (.018, .041, -.034, .188, p["teak"]),
        ]:
            rings = [[(x, side*(b-inset-w), top+offset+h)
                      for w,h in [(0,0),(width,0),(width,height),(0,height)]]
                     for x, b, top, shift in STATIONS]
            loft("Curved gunwale", rings, mat, .011)
        # Flaking waterline paint, fitted to each plank's tapered surface.
        rng = Random(662+side)
        flecks, faces, slots = [], [], []
        for _ in range(165):
            i = rng.randrange(2, 12)
            j = rng.choice([1, 1, 2, 3, 4])
            def edge(s, u):
                x, b, top, shift = STATIONS[s]
                d, w = profile[u]
                return Vector((x + d*shift, side*(b*w+.003+.018*(u-j)), top-(top+.7)*d-.004*(u-j)))
            a, b, c, d = edge(i,j), edge(i+1,j), edge(i,j+1), edge(i+1,j+1)
            u, v = rng.uniform(.12,.88), rng.uniform(.2,.85)
            du, dv = rng.uniform(.01,.11), rng.uniform(.02,.095)
            mark = [(u-du,v), (u+.2*du,v-dv), (u+du,v-.43*dv), (u-.25*du,v+.52*dv)]
            faces.append(tuple(range(len(flecks), len(flecks)+4))[::side])
            flecks.extend(a.lerp(b,s).lerp(c.lerp(d,s),t) for s,t in mark)
            slots.append(rng.choice([0,1,1,2]))
        mesh("Worn paint", flecks, faces, [p["oak"],p["cream"],p["dark"]], slots=slots)
    for idx in (0, -1):
        x, b, top, shift = STATIONS[idx]
        rings = []
        for d, w in profile:
            u, v, z = x + d*shift, b*w, top - (top+.7)*d
            rings.append([(u+a, s*v,z) for a,s in [(-.04,-1),(.04,-1),(.04,1),(-.04,1)]])
        loft("Transom" if idx == 0 else "Stem", rings, p["navy"], .009)
    bar("Stern rub rail", (-3.86,-1,1.09), (-3.86,1,1.09), .19, .15, p["ivory"], .025)
    bar("Keel", (-3.46,0,-.63), (3.2,0,-.63), .35, .25, p["dark"], .04)
    # Deck planks cut to the changing half-breadth of the hull.
    for i in range(30):
        rings = []
        for q in (i, i+.965):
            x = -3.63 + q*.24
            idx = next(j for j,s in enumerate(STATIONS) if s[0] >= x)
            x0,b0,z0,_ = STATIONS[idx-1]
            x1,b1,z1,_ = STATIONS[idx]
            f = (x-x0)/(x1-x0)
            # Narrow the planks around the raked stem and transom.
            setback = .075 + .12*max(0, x-1.61) + .31*max(0, -3.4-x)
            w = max(.022,b0+(b1-b0)*f-setback)
            z = .71 + max(0, x-1.5)**1.58*.154
            rings.append([(x,y*w,z+h) for y,h in [(-1,-.12),(1,-.12),(1,0),(-1,0)]])
        loft("Deck slat", rings, p["teak" if i%4 == 0 else "oak"], .006)


def stern_mark(p):
    lettering = bpy.data.curves.new("Registration", "FONT")
    lettering.body = "F S H I N G"
    lettering.align_x = "CENTER"
    lettering.align_y = "CENTER"
    lettering.size = .207
    lettering.extrude = .003
    label = bpy.data.objects.new("Registration", lettering)
    bpy.context.collection.objects.link(label)
    lettering.materials.append(p["ivory"])
    bpy.context.view_layer.update()
    evaluated = label.evaluated_get(bpy.context.evaluated_depsgraph_get())
    data = bpy.data.meshes.new_from_object(evaluated)
    # Unreal's stern camera looks along +X. Map the baseline to +Y and
    # extrude towards -X. Reflecting the glyphs reverses their winding.
    for vertex in data.vertices:
        x, y, z = vertex.co
        vertex.co = (-3.846-z, x, .756+y)
    data.flip_normals()
    data.update()
    mark = bpy.data.objects.new("Registration", data)
    bpy.context.collection.objects.link(mark)
    bpy.data.objects.remove(label, do_unlink=True)
    box((-3.815,0,.756),(.053,1.215,.272),p["dark"],.022)
    for z in (.628,.884):
        tube((-3.85,-.581,z),(-3.85,.581,z),.011,p["brass"],8)


def lamp(pos, p):
    x,y,z = pos
    for a,b,r,m in [(0,.11,.18,"iron"),(.11,.165,.2,"brass"),(.155,.42,.138,"amber"),
                    (.417,.47,.194,"iron"),(.465,.54,.115,"brass")]:
        tube((x,y,z+a),(x,y,z+b),r,p[m],16,.009)
    for i in range(4):
        u,v = x+.149*cos(i*pi/2),y+.149*sin(i*pi/2)
        tube((u,v,z+.14),(u,v,z+.44),.012,p["iron"],6)


def wheelhouse(p):
    # A forward-raked pilothouse with separate gaskets and polished brightwork.
    contour = [(-1.17,.7),(1.39,.7),(1.39,1.66),(1.66,2.72),(-1.17,2.72)]
    panel("Wheelhouse", [(x,-.987,z) for x,z in contour], (0,1.974,0), p["ivory"], .043)
    box((.103,0,.928),(2.59,2.01,.46),p["navy"],.021)
    box((.23,0,2.784),(3.16,2.29,.165),p["navy"],.048)
    box((.23,0,2.855),(3.06,2.198,.06),p["cream"],.02)
    box((.23,0,2.686),(3.115,2.215,.06),p["brass"],.012)
    for side in (-1,1):
        for y,w,h,m in [(.998,.88,1.77,"teak"),(1.018,.818,1.708,"cream"),(1.04,.745,1.62,"ivory")]:
            box((-.43,side*y,1.634),(w,.046,h),p[m],.018)
        for z in (1.21,2.18):
            box((-.8,side*1.079,z),(.126,.032,.069),p["brass"])
        for y,r,m in [(1.065,.244,"iron"),(1.091,.215,"brass"),(1.105,.177,"glass")]:
            tube((-.423,side*(y-.016),2.047),(-.423,side*y,2.047),r,p[m],28,.006)
        for j in range(8):
            a = j*tau/8
            oval((-.423+.204*cos(a),side*1.096,2.047+.204*sin(a)),(.013,.01,.013),p["steel"],8,4)
        box((-.15,side*1.081,1.53),(.057,.048,.146),p["iron"])
        tube((-.15,side*1.121,1.55),(-.31,side*1.121,1.55),.022,p["brass"])
        for y,s,m in [(1,.06,"cream"),(1.021,.013,"iron"),(1.034,-.038,"glass")]:
            pts = [(.287-s,1.753-s),(1.226+s,1.753-s),(1.426+s,2.512+s),(.287-s,2.512+s)]
            panel("Wheelhouse light",[(x,y*side,z) for x,z in pts], (0,.03*side,0),p[m],.012)
        for x,y in [(-.92,.88),(.76,.88)]:
            tube((x,y*side,2.875),(x,y*side,3.004),.033,p["steel"])
        tube((-.98,.88*side,3.005),(.81,.88*side,3.005),.026,p["steel"])
        tube((-.997,side*1.081,1.38),(-.997,side*1.081,2.42),.026,p["brass"])
        for z in (1.38,2.42):
            tube((-.997,side*.98,z),(-.997,side*1.081,z),.027,p["brass"])
        for y in (.215,.64):
            box((-.26,y*side,2.909),(.64,.032,.041),p["teak"])
        # Windshield and wiper along the cabin rake.
        for offset,pad,m in [(0,0,"iron"),(.025,.048,"glass")]:
            pts = [(y*side,z) for y,z in [(.035+pad,1.76+pad),(.875-pad,1.76+pad),
                                          (.875-pad,2.52-pad),(.035+pad,2.52-pad)]]
            panel("Windshield",[(1.4+(z-1.66)*.255+offset,y,z) for y,z in pts],(.03,0,0),p[m])
        tube((1.522,side*.304,1.79),(1.672,side*.647,2.36),.019,p["black"])
        tube((1.645,side*.433,2.23),(1.723,side*.808,2.47),.021,p["black"])
        # Aft windows catch sky from the sailing camera.
        box((-1.188,side*.447,2.089),(.065,.76,.719),p["iron"],.028)
        box((-1.225,side*.447,2.089),(.028,.67,.622),p["glass"],.012)
    ring((-1.282,-.462,1.398),"X",.295,.071,[p["orange"],p["ivory"]],32,
         lambda i,j: int(i%8 < 2))
    ring((-1.27,-.462,1.398),"X",.394,.015,p["rope"])
    for i in range(5):
        box((-1.213,.44,1.244+i*.082),(.054,.524,.043),p["iron"],.01)
    lamp((.892,0,2.884),p)
    for z0,z1,r,m in [(2.88,3.092,.152,"iron"),(3.08,3.362,.117,"black"),(3.322,3.4,.148,"brass")]:
        tube((-.912,.469,z0),(-.912,.469,z1),r,p[m],16,.01)
    tube((-.912,.469,3.402),(-.912,.469,3.407),.112,p["black"],16)
    tube((-.803,-.487,2.86),(-.924,-.487,3.88),.018,p["iron"])
    oval((-.919,-.487,3.885),(.03,.03,.043),p["orange"],10,5)


def cargo(x, y, z, p):
    box((x,y,z+.3),(.934,.733,.605),p["teak"],.015)
    for i in range(4):
        box((x-.36+i*.24,y,z+.603),(.233,.753,.046),p["oak"],.006)
    for side in (-1,1):
        for i in range(3):
            box((x,y+side*.368,z+.123+.174*i),(.951,.048,.164),p["oak"],.006)
            box((x+side*.471,y,z+.123+.174*i),(.04,.745,.164),p["oak"],.006)
        a, b = (x-.393,y+.402*side,z+.078), (x+.393,y+.402*side,z+.568)
        bar("Crate brace",a,b,.055,.089,p["teak"])
        a, b = (x+.495*side,y-.315,z+.078), (x+.495*side,y+.315,z+.568)
        bar("Crate brace",a,b,.052,.082,p["teak"])
        for h in (.054,.56):
            box((x,y+.414*side,z+h),(1.04,.055,.094),p["teak"],.006)
            box((x+.498*side,y,z+h),(.052,.828,.094),p["teak"],.006)
        for u in (-.335,.335):
            box((x+u,y+.444*side,z+.32),(.055,.017,.617),p["iron"],.003)
            for h in (.057,.556):
                oval((x+u,y+.456*side,z+h),(.017,.011,.017),p["steel"],8,4)
        box((x+side*.335,y,z+.638),(.055,.857,.025),p["iron"],.004)


def derrick(p):
    tube((-1.697,0,.7),(-1.697,0,3.67),.103,p["teak"],16,.013)
    for z in (.8,1.021,2.055,2.22,3.14,3.531):
        tube((-1.697,0,z),(-1.697,0,z+.113),.137,p["iron"],14,.01)
    tube((-1.697,0,2.178),(-3.412,0,3.389),.087,p["teak"],14,.011)
    tube((-3.172,0,3.22),(-3.43,0,3.407),.098,p["iron"],14,.01)
    for y in (-.063,.063):
        cord([(-1.697,y,3.183),(-2.561,y,3.189),(-3.298,y,3.31),(-3.298,y,2.741)],.014,p["black"])
    tube((-1.7,0,1.078),(-3.264,0,3.263),.017,p["black"])
    for y,r,m in [(.133,.138,"iron"),(.074,.203,"brass"),(.046,.228,"iron")]:
        tube((-3.298,-y,2.606),(-3.298,y,2.606),r,p[m],18,.007)
    for side in (-1,1):
        tube((-3.298,.088*side,2.606),(-3.298,.151*side,2.606),.089,p["brass"],12,.009)
        tube((-3.298,.148*side,2.606),(-3.298,.17*side,2.606),.05,p["iron"],6)
    ring((-3.298,0,2.311),"X",.086,.023,p["iron"],14)
    cord([(-3.298,0,2.25),(-3.298,0,2.138),(-3.226,0,2.045),(-3.216,0,1.963),
          (-3.26,0,1.906),(-3.36,0,1.891),(-3.422,0,1.947),(-3.45,0,2.058)],.032,p["iron"],10)
    # Sheet winch with helical winding and crank.
    tube((-1.71,-.314,1.507),(-1.71,.314,1.507),.123,p["iron"],16)
    for y in (-.22,.22):
        tube((-1.71,y-.023,1.507),(-1.71,y+.023,1.507),.206,p["brass"],18,.009)
    cord([(-1.71+.143*cos(i*pi/6),-.18+.36*i/120,1.507+.143*sin(i*pi/6))
          for i in range(121)],.018,p["rope"],6)
    tube((-1.71,-.317,1.507),(-1.896,-.317,1.589),.022,p["brass"])
    tube((-1.896,-.317,1.589),(-1.896,-.468,1.589),.037,p["teak"])


def boat(p):
    hull(p)
    stern_mark(p)
    wheelhouse(p)
    derrick(p)
    cargo(-2.557, -.58, .71, p)
    for side in (-1,1):
        for x,y,z in [(-2.8,1.38,.98),(.317,1.492,.97),(1.822,1.334,1.16)]:
            cord([(x-.214,side*(y-.064),z+.052),(x,side*(y+.138),z-.056),
                  (x+.214,side*(y-.064),z+.068)],.023,p["rope"])
            ring((x,(y+.117)*side,z-.344),"Y",.275,.092,p["black"],28)
            for w in (-.065,.065):
                ring((x,(y+.117+w)*side,z-.344),"Y",.302,.015,p["iron"],24)
        for x,y,z in [(-3.412,1.176,1.086),(3.017,.78,1.485)]:
            tube((x,y*side,z),(x,y*side,z+.135),.056,p["iron"])
            tube((x-.158,y*side,z+.133),(x+.158,y*side,z+.133),.047,p["iron"],10,.008)
        points = [(x,y*side,z) for x,y,z in [(1.764,1.216,1.19),(2.467,1.037,1.347),
                                                (3.131,.724,1.521),(3.824,.206,1.739)]]
        for x,y,z in points:
            tube((x,y,z-.028),(x,y,z+.364),.028,p["steel"])
        cord([(x,y,z+.364) for x,y,z in points],.027,p["steel"])
        tube((.89,side*.953,2.856),(.89,side*.953,2.983),.077,
             paint("Nav light","d4272b" if side < 0 else "3bc48a",.15,.03,1.35))
        tube((.89,side*.953,2.982),(.89,side*.953,3.009),.084,p["iron"])
    # Mooring coil laid in the aft well, and a buoy line ready on deck.
    for i in range(5):
        ring((-2.649,.632,.766+.043*i),"Z",.345-.021*i,.032,p["rope"])
    cord([(-2.689,.365,.92),(-2.96,.318,.756),(-3.228,.424,.739),
          (-3.479,.315,.754),(-3.583,.661,.759)],.026,p["rope"])
    for i in range(3):
        oval((-3.424,-.618+i*.287,.919),(.14,.14,.244),p["orange"])
        tube((-3.424,-.618+i*.287,1.116),(-3.424,-.618+i*.287,1.19),.055,p["ivory"])
    tube((2.423,0,.84),(2.423,0,1.339),.136,p["iron"],14,.009)
    tube((2.423,0,1.325),(2.423,0,1.414),.174,p["brass"],14,.012)
    for i in range(4):
        ring((2.435,0,1.016+.052*i),"Z",.162,.028,p["rope"])
    for side in (-1,1):
        tube((-3.813,side*.681,.627),(-3.854,side*.681,.627),.109,p["brass"],16,.01)
        tube((-3.85,side*.681,.627),(-3.868,side*.681,.627),.074,p["black"],16)


def buoy(p):
    round_body("Mooring float", [(-.494,.16,.16),(-.234,.479,.479),(.165,.577,.577),
                               (.276,.565,.565),(.43,.328,.328)],p["orange"],24)
    for z,r,h,m in [(.12,.593,.091,"ivory"),(.397,.39,.065,"iron"),(.45,.138,1.507,"orange"),
                    (.715,.146,.339,"ivory"),(1.493,.167,.092,"iron"),(1.901,.26,.096,"iron")]:
        tube((0,0,z),(0,0,z+h),r,p[m],18,.009)
    for i in range(4):
        x,y = cos(i*pi/2),sin(i*pi/2)
        tube((x*.338,y*.338,.463),(x*.131,y*.131,1.57),.025,p["iron"],8)
        ring((x*.407,y*.407,.352),"Y" if x*x>.1 else "X",.082,.021,p["brass"],16)
    lamp((0,0,1.996),p)


def hook(p):
    ring((0,0,.176),"Y",.04,.011,p["brass"])
    cord([(0,0,.14),(0,0,-.108),(.009,0,-.155),(.034,0,-.192),(.069,0,-.207),
          (.119,0,-.202),(.151,0,-.178),(.168,0,-.134),(.161,0,-.091),(.148,0,-.053)],
         .013,p["steel"],10)
    panel("Barb",[(.139,-.01,-.025),(.119,-.01,-.093),(.17,-.01,-.108)],(0,.02,0),p["brass"],.003)
    tube((0,0,.044),(0,0,.139),.019,p["orange"])
    for z in (.052,.078,.104,.13):
        ring((0,0,z),"Z",.021,.006,p["ivory"],14)


def skipper(p):
    coat = paint("Oilskin", "efa928", .37)
    shadow = paint("Taped seams", "b76312", .5)
    wool = paint("Wool", "a63824", .92)
    skin = paint("Weathered", "c87950", .6)
    blush = paint("Cheeks", "b45238", .6)
    beard = paint("Chestnut", "492a26", .9)
    bib = paint("Denim", "284557", .8)
    # Sweater and storm collar under the open edges of a waterproof smock.
    round_body("Sou'wester coat", [(.772,.198,.248),(.8,.192,.244),(.898,.17,.23),
               (.94,.153,.211),(1.032,.161,.219),(1.18,.158,.227),
               (1.3,.15,.255),(1.376,.133,.214),(1.409,.123,.129)],coat)
    round_body("Coat hem", [(.767,.2,.251),(.785,.201,.252),(.813,.195,.248)],shadow)
    round_body("Reflector",[(1.135,.163,.227),(1.183,.163,.232)],p["ivory"])
    round_body("Collar",[(1.331,.136,.169),(1.377,.152,.172),
                          (1.427,.157,.177,-.024),(1.443,.15,.162,-.025)],shadow)
    oval((-.129,0,1.326),(.096,.197,.162),coat)
    for z in (1.314,1.369):
        cord([(-.133-.081*cos(i*pi/14),.176*sin(i*pi/14),z-.039*cos(i*pi/14))
              for i in range(-7,8)],.009,shadow)
    box((.163,0,1.065),(.02,.05,.552),shadow,.007)
    for z in (.867,1,1.133,1.268):
        tube((.171,0,z),(.185,0,z),.013,p["brass"],8)
    for side in (-1,1):
        # Separate glove thumbs, storm cuffs and a bent sleeve on each side.
        round_body("Sleeve", [
            (.906,.063,.059,.079,.283*side),(.962,.088,.083,.062,.293*side),
            (1.042,.086,.08,.012,.307*side),(1.086,.092,.079,-.005,.303*side),
            (1.116,.08,.074,-.012,.288*side),(1.143,.098,.087,-.011,.281*side),
            (1.293,.093,.082,0,.231*side),(1.346,.074,.074,0,.214*side),
            (1.374,.043,.047,0,.186*side)],coat,14)
        for z0,z1,w,mat,x,y in [(.87,.93,.071,bib,.077,.286),(.928,.955,.081,shadow,.07,.288),
                              (1.193,1.24,.098,p["ivory"],-.009,.257)]:
            tube((x,side*(y+.009),z0),(x-.002,side*(y-.009),z1),w,mat,14,.003)
        oval((.084,side*.283,.823),(.065,.05,.091),p["black"],12)
        oval((.134,side*.257,.849),(.032,.03,.047),bib,10,6)
        box((.139,side*.105,.934),(.038,.123,.149),shadow,.015)
        box((.156,side*.105,.979),(.031,.132,.061),coat,.013)
        oval((.175,side*.105,.973),(.009,.012,.012),p["brass"],8,4)

    # Wind-red face, knitted watch cap, eyebrows and a full tapered beard.
    oval((.014,0,1.567),(.144,.142,.182),skin,24,14)
    oval((-.047,0,1.567),(.119,.151,.145),beard)
    round_body("Beard",[(1.35,.045,.049,.096),(1.387,.09,.098,.079),
               (1.449,.125,.139,.041),(1.505,.118,.148,.042),
               (1.553,.105,.141,.025)],beard)
    for side in (-1,1):
        oval((.003,.14*side,1.562),(.041,.027,.056),skin,12)
        oval((.094,.085*side,1.554),(.054,.039,.046),skin,12)
        oval((.143,.054*side,1.602),(.017,.023,.028),p["ivory"],12)
        oval((.158,.053*side,1.601),(.009,.014,.02),p["black"],12)
        oval((.166,.05*side,1.609),(.003,.005,.006),p["ivory"],8,4)
        cord([(.148,.026*side,1.635),(.143,.057*side,1.642),(.126,.084*side,1.636)],.011,beard)
        oval((.153,.042*side,1.502),(.029,.055,.024),beard,12)
    cord([(.158,-.051,1.483),(.17,0,1.467),(.158,.051,1.483)],.007,skin)
    oval((.157,0,1.56),(.045,.035,.039),blush)
    round_body("Watch cap",[(1.657,.157,.158), (1.711,.154,.15),
               (1.756,.137,.134,-.012),(1.799,.083,.09,-.026),
               (1.818,.029,.028,-.046)],wool,24)
    round_body("Cap fold",[(1.643,.158,.155),(1.653,.17,.164),
               (1.705,.166,.161),(1.712,.154,.15)],wool,28)
    for i in range(24):
        a = tau*i/24
        tube((.168*cos(a),.163*sin(a),1.655),(.164*cos(a),.158*sin(a),1.7),.0048,wool,6)
    box((.171,0,1.676),(.009,.055,.037),p["cream"],.004)
    box((.177,0,1.676),(.005,.023,.014),p["navy"],.001)


def vendor(p, market):
    """Counter staff share the skipper's scale, hip and face proportions."""
    cloth = paint("Market linen", "208579", .78) if market else paint("Duck canvas", "c45b2e", .73)
    bib = p["ivory"] if market else p["navy"]
    skin = paint("Complexion", "b87350" if market else "965539", .59)
    hair = paint("Hair", "362223" if market else "493731", .87)
    cap = paint("Scarf" if market else "Service cap", "cf392d" if market else "164968", .78)
    glove = paint("Nitrile" if market else "Suede", "7bccc5" if market else "e69a39", .44)
    round_body("Work shirt", [(.76,.17,.22),(.95,.16,.215),(1.17,.17,.24),
                             (1.31,.153,.255),(1.36,.134,.218),(1.403,.102,.125)],cloth)
    round_body("Neck",[(1.345,.098,.102),(1.51,.093,.104)],skin)
    round_body("Ribbed collar",[(1.367,.12,.143),(1.409,.115,.127)],bib)
    # A curved bib, straps and rivets, clearly visible above the counter.
    rings = []
    for z,w,front in [(.76,.198,.187),(.956,.186,.18),(1.115,.155,.196),(1.295,.126,.199)]:
        rings.append([(front-.051*t*t,w*t,z) for t in (-1,-.5,0,.5,1)] +
                     [(front-.021-.051*t*t,w*t,z) for t in (1,.5,0,-.5,-1)])
    loft("Apron" if market else "Overalls",rings,bib,.005)
    for s in (-1,1):
        bar("Strap",(.169,s*.105,1.245),(.107,s*.149,1.367),.036,.02,bib,.005)
        tube((.158,s*.097,1.257),(.185,s*.097,1.257),.013,p["brass"],10)
        waving = market and s == -1
        holding = not market and s == 1
        shoulder = Vector((0,s*.22,1.295))
        elbow = Vector((.075,s*(.432 if waving else .311),1.182 if waving else 1.086))
        palm = Vector((.17,-.48,1.462) if waving else
                      ((.27,.243,1.235) if holding else (.256,s*.171,1.048)))
        arm = (palm-elbow).normalized()
        oval(shoulder,(.091,.091,.084),cloth,14)
        tube(shoulder,elbow,.087,cloth,14,.014)
        oval(elbow,(.086,.088,.084),cloth,14)
        tube(elbow,palm-arm*.082,.076,cloth,14,.012)
        tube(palm-arm*.122,palm-arm*.078,.081,bib,14,.006)
        tube(palm-arm*.078,palm-arm*.02,.055,glove,12)
        oval(palm,(.045,.062,.071) if waving else (.068,.058,.066),glove,14)
        oval(palm+Vector((.023,-s*.048,.022)),(.03,.035,.044),glove,10)
        if waving:
            for j in range(4):
                d = j-1.5
                tip = palm+Vector((0,.035*d,.148-.022*abs(d)))
                tube(palm+Vector((0,.025*d,.036)),tip,.014,glove,8)
                oval(tip,(.014,.014,.014),glove,8,5)
    oval((.014,0,1.557),(.144,.142,.171),skin,24,14)
    oval((-.055,0,1.58),(.116,.151,.147),hair)
    for s in (-1,1):
        oval((.003,.141*s,1.554),(.04,.027,.056),skin,12)
        oval((.143,.054*s,1.598),(.017,.023,.027),p["ivory"],12)
        oval((.158,.053*s,1.598),(.009,.014,.02),p["black"],12)
        oval((.166,.05*s,1.607),(.003,.005,.006),p["ivory"],8,4)
        cord([(.147,.024*s,1.631),(.143,.057*s,1.639),(.126,.083*s,1.628)],.01,hair)
    oval((.152,0,1.553),(.035,.028,.03),skin)
    cord([(.14,-.043,1.496),(.146,0,1.48),(.14,.043,1.496)],.006,hair)
    if market:
        # A knotted red kerchief, bun, gold hoops and a scalloped apron pocket.
        oval((-.167,0,1.666),(.101,.11,.109),hair)
        round_body("Kerchief",[(1.645,.151,.162),(1.692,.16,.168),
                               (1.738,.134,.133),(1.765,.078,.086,-.018)],cap,24)
        oval((.103,-.104,1.731),(.044,.05,.046),cap,12)
        for s in (-1,1):
            oval((.09,-.104+s*.061,1.766),(.034,.056,.042),cap,12)
            ring((.039,s*.157,1.491),"X",.027,.006,p["brass"],14)
            oval((.117,.115*s,1.658),(.046,.037,.054),hair,12)
        for i in range(12):
            a = i*tau/12
            oval((.158*cos(a),.162*sin(a),1.68),(.009,.009,.011),p["ivory"],8,4)
        box((.202,0,1.146),(.017,.165,.118),cloth,.008)
        cord([(.214,-.08,1.201),(.214,0,1.181),(.214,.08,1.201)],.008,p["ivory"])
    else:
        # Cap visor with raised welding goggles, moustache and open spanner.
        round_body("Peak",[(1.643,.161,.168),(1.724,.168,.174),
                           (1.778,.131,.14),(1.809,.061,.07)],cap,24)
        oval((.131,0,1.669),(.135,.16,.019),cap,20)
        for s in (-1,1):
            oval((.146,s*.04,1.507),(.027,.059,.022),hair,12)
            tube((.119,s*.071,1.733),(.182,s*.071,1.733),.065,p["iron"],18,.007)
            tube((.18,s*.071,1.733),(.19,s*.071,1.733),.052,p["glass"],18)
            ring((.19,s*.071,1.733),"X",.052,.008,p["brass"],18)
        box((.203,0,1.175),(.018,.139,.046),p["cream"],.006)
        bar("Spanner",(.277,.199,1.1),(.277,.321,1.457),.043,.025,p["steel"],.006)
        ring((.277,.196,1.088),"X",.037,.013,p["steel"],14)
        cord([(.277,.327+.064*cos(a),1.488+.064*sin(a))
              for a in (2.02+i*.32 for i in range(15))],.021,p["steel"],8)


def leg(side,p):
    y = .111*side
    def turned(name, rows, mat):
        round_body(name,[(h-.86,a,b,x,y) for h,a,b,x in rows],mat,16)
    turned("Waterproof trousers",[(.286,.076,.081,.006),(.363,.091,.09,.013),
          (.42,.083,.087,.01),(.453,.101,.093,.021),(.492,.091,.088,.019),
          (.523,.108,.097,.017),(.631,.114,.104,.015),
          (.779,.127,.108,0),(.874,.113,.102,0),(.901,.096,.085,0)],p["navy"])
    turned("Wellies",[(.043,.158,.086,.053),(.094,.158,.09,.055),
          (.127,.134,.087,.037),(.17,.092,.079,.004),(.204,.088,.083,0),
          (.31,.098,.092,.009),(.342,.104,.099,.011)],p["black"])
    turned("Boot rim",[(.31,.103,.099,.01),(.344,.109,.106,.011),
          (.353,.102,.098,.011)],p["orange"])
    turned("Tread",[(.005,.153,.084,.055),(.017,.168,.095,.055),
                   (.048,.169,.095,.055),(.061,.158,.088,.053)],p["iron"])
    for x in (-.061,.003,.071,.138):
        box((x,y,-.849),(.036,.13,.022),p["black"],.005)


def build(name):
    p = palette()
    parts = {"Boat": boat, "Hook": hook, "Buoy": buoy, "Skipper": skipper,
             "Fishmonger": lambda m: vendor(m, True), "Mechanic": lambda m: vendor(m, False),
             "LeftLeg": lambda m: leg(-1,m), "RightLeg": lambda m: leg(1,m)}
    if name in parts:
        parts[name](p)
    else:
        fish(name,p)


# Origin at mid length, tail to the left. Each station defines X, lateral
# radius, dorsal height and lower depth. The markings use per-face paint.
FISH = {
    "Bluegill": (
        ["283e3b","4f7b60","9da761","f7ac43","314d42","d6ac63","695e4b"],
        [(-.307,.019,.066,.065),(-.244,.029,.076,.084),(-.135,.069,.153,.16),
         (.019,.112,.216,.223),(.157,.118,.239,.227),(.288,.103,.198,.171),
         (.395,.073,.12,.102),(.465,.037,.043,.047),(.496,.015,.003,.009)],
        .377,.052,.039,.181,.058),
    "Perch": (
        ["244539","8b9140","e0ae36","ffe6a1","3e552e","de6426","83612b"],
        [(-.335,.021,.043,.047),(-.233,.032,.052,.061),(-.109,.057,.098,.089),
         (.045,.081,.153,.137),(.204,.09,.171,.151),(.311,.083,.144,.119),
         (.421,.057,.063,.072),(.478,.025,.022,.036),(.493,.01,.003,.006)],
        .394,.041,.035,.157,.085),
    "Pike": (
        ["31442c","4b642c","828445","ded1a1","ecd27a","ab6c32","51472f"],
        [(-.34,.014,.035,.031),(-.277,.027,.052,.047),(-.16,.048,.072,.063),
         (.093,.061,.087,.083),(.229,.054,.074,.062),(.312,.049,.059,.044),
         (.372,.04,.029,.03),(.462,.037,.018,.023),(.496,.019,.008,.011)],
        .329,.027,.022,.117,.057),
    "Snapper": (
        ["833d46","bf5d52","eb9b84","f0d5bc","f8b09d","c75b47","8b4d4f"],
        [(-.31,.018,.038,.041),(-.228,.039,.067,.052),(-.136,.061,.116,.093),
         (.039,.087,.16,.135),(.207,.097,.193,.158),(.313,.083,.178,.134),
         (.375,.073,.148,.112),(.453,.047,.046,.056),(.495,.012,.009,.01)],
        .378,.066,.033,.154,.095),
    "Kingfish": (
        ["203b50","466471","98acb4","e4eade","ffc03c","e2a62c","a97a2e"],
        [(-.345,.013,.021,.018),(-.289,.022,.031,.031),(-.164,.049,.059,.061),
         (-.021,.07,.089,.094),(.158,.084,.115,.117),(.254,.082,.115,.112),
         (.38,.055,.077,.073),(.468,.028,.027,.035),(.495,.01,.004,.007)],
        .387,.029,.023,.159,.105),
    "Tuna": (
        ["122837","204560","7e99ad","d8e1e3","4d8292","f4ad26","37506b"],
        [(-.372,.015,.021,.023),(-.308,.017,.036,.032),(-.184,.05,.072,.075),
         (.022,.094,.128,.126),(.188,.11,.148,.137),(.303,.093,.121,.098),
         (.397,.067,.071,.072),(.46,.034,.036,.035),(.496,.012,.004,.004)],
        .379,.035,.023,.186,.116),
}


def fin(base, edge, skin, rib, thickness=.002):
    # Section rings follow each fin ray. The trailing edge is both tapered
    # and scalloped, including the membrane between the two tail lobes.
    rings = []
    for i, (a, b) in enumerate(zip(base, edge, strict=True)):
        v, w = Vector(a), Vector(b)
        tangent = Vector(edge[min(i+1,len(edge)-1)]) - Vector(edge[max(i-1,0)])
        normal = tangent.cross(w-v).normalized()*thickness
        rings.append([v-normal, w-normal*.35, w+normal*.35, v+normal])
    loft("Fin membrane", rings, skin, smooth=True)
    for a,b in zip(base[::2],edge[::2]):
        tube(a,b,thickness*1.08,rib,5)


def fish(name,p):
    colours, rows, eye_x, eye_z, eye_r, reach, fork = FISH[name]
    materials = [paint(name+" scales", colour, .295, .21) for colour in colours]
    rng = Random(337)
    def station(x):
        for j,(a,b) in enumerate(zip(rows,rows[1:])):
            if x <= b[0]:
                t = max(0,(x-a[0])/(b[0]-a[0]))
                prior = rows[max(0,j-1)]
                after = rows[min(len(rows)-1,j+2)]
                def radius(i):
                    u = (b[i]-prior[i])/(b[0]-prior[0])
                    v = (after[i]-a[i])/(after[0]-a[0])
                    return (a[i] + (b[i]-a[i])*t*t*(3-2*t)
                            + t*(1-t)*(b[0]-a[0])*((1-t)*u-t*v))
                return tuple(radius(i) for i in (1,2,3))
        return rows[-1][1:]

    def surface(x,z):
        r, top, bottom = station(x)
        return r*sqrt(max(0,1 - (z/(top if z >= 0 else bottom))**2))

    rings = []
    n = 36
    for a,b in zip(rows,rows[1:]):
        for i in range(6):
            x = a[0]+(b[0]-a[0])*i/6
            r,top,bottom = station(x)
            rings.append([(x,r*cos(tau*k/n),sin(tau*k/n)*(top if k <= n//2 else bottom))
                          for k in range(n)])
    x,r,top,bottom = rows[-1]
    rings.append([(x,r*cos(tau*k/n),sin(tau*k/n)*(top if k <= n//2 else bottom))
                  for k in range(n)])

    def markings(i,j):
        x = rings[i][0][0]
        v = sin(tau*(j+.5)/n)
        tone = 0 if v>.71 else 1 if v>.1 else 2 if v>-.6 else 3
        if name in {"Bluegill","Perch"} and x<.295:
            band = cos(tau*(x-.015*v*v)*7.8)
            if band > (.46 if name == "Bluegill" else .07) - v*.39 and v > -.55+sin(x*63)*.16:
                return 4
        if name == "Kingfish" and -.18<v<.18:
            return 4
        if name == "Tuna" and v<-.07 and abs(v+.34)<.28 and i%4==0 and x<.21:
            return 4
        return tone

    loft(name,rings,materials,smooth=True,face_paint=markings)
    # Spots follow the changing body section. Each oval is a small convex
    # patch, independent of the coarser mesh used for the broad flank bands.
    spots, faces, indices = [], [], []
    for i in range(15):
        for j in range(5):
            x = -.23 + .033*i + (.013 if j%2 else 0) + rng.uniform(-.005,.005)
            depth = -.43+.248*j+rng.uniform(-.043,.043)
            z = depth*station(x)[1 if depth>0 else 2]
            if name in {"Tuna","Kingfish"} and depth < .3:
                continue
            if name == "Bluegill" and (.186 < x or depth < -.15):
                continue
            if name == "Snapper" and depth < -.1:
                continue
            if rng.random() < .25:
                continue
            extent = rng.uniform(.008,.016) if name=="Pike" else rng.uniform(.003,.008)
            for side in (-1,1):
                first = len(spots)
                for k in range(8):
                    u, v = x+extent*cos(k*tau/8), z+extent*.58*sin(k*tau/8)
                    spots.append((u,side*(surface(u,v)+.0018),v))
                faces.append(tuple(range(first,first+8))[::-side])
                indices.append(4 if name in {"Pike","Snapper"} else 2)
    mesh("Iridescent spots",spots,faces,materials,slots=indices)

    # Broad sunfish fan, forked perch tail or the very deep lunate tuna fin.
    tail = rows[0]
    base, edge = [], []
    for i in range(17):
        t = i/8-1
        base.append((tail[0]+.022,0,t*tail[2]*.92))
        x = -.5 + fork*(1-abs(t)**.72)
        z = reach*t*(1-.03*(i%2))
        edge.append((x,.013*sin(t*pi),z))
    fin(base,edge,materials[5],materials[6],.003)
    sails = {
        "Bluegill":[(-.213,.256,.115,1),(-.198,.09,.076,-1)],
        "Perch":[(-.243,-.079,.059,1),(-.055,.238,.111,1),(-.178,-.062,.049,-1)],
        "Pike":[(-.243,-.102,.065,1),(-.211,-.093,.049,-1)],
        "Snapper":[(-.178,.281,.071,1),(-.159,.017,.042,-1)],
        "Kingfish":[(-.235,.101,.079,1),(-.155,.066,.053,-1)],
        "Tuna":[(-.153,-.02,.138,1),(.018,.201,.094,1),(-.178,-.035,.091,-1)],
    }
    for start,end,height,sign in sails[name]:
        base, edge = [], []
        for i in range(17):
            t = i/16
            x = start+(end-start)*t
            z = station(x)[1 if sign>0 else 2]*sign
            h = (.11+.89*sin(pi*t)**.68) * (1 if i%2==0 else .78)
            if name in {"Tuna","Kingfish"}:
                h *= t**2*1.7+.11
            base.append((x,0,z*.91))
            edge.append((x-height*h*.63,0,z+height*h*sign))
        fin(base,edge,materials[5 if name!="Tuna" else 6],materials[6],.0025)
    if name=="Tuna":
        for s in (-1,1):
            for i in range(6):
                x = -.312+i*.027
                z = s*station(x)[1]
                panel("Finlet",[(x,-.002,z*.73),(x+.022,-.002,z*.79),(x-.015,-.002,z+s*.023)],
                      (0,.004,0),materials[5],0)

    for s in (-1,1):
        # Gill covers hug the moving flank. The eye and pupil stand proud.
        gill_x = eye_x-(.111 if name!="Pike" else .091)
        line = []
        for i in range(10):
            t = i/9
            x = gill_x-.026*sin(t*pi)+.026*t
            z = station(x)[1]*(.61-1.24*t)
            line.append((x,s*(surface(x,z)+.0025),z))
        cord(line,.004,materials[0],5)
        if name=="Bluegill":
            oval((.209,s*surface(.209,.063),.063),(.039,.01,.031),p["black"],12,6)
        y = s*surface(eye_x,eye_z)
        for off,scale,mat in [(0,1.15,materials[0]),(.15,1,p["brass"]),(.31,.669,p["black"])]:
            oval((eye_x,y+s*off*eye_r,eye_z),(scale*eye_r,.26*eye_r,scale*eye_r),mat,14,6)
        oval((eye_x+.2*eye_r,y+s*eye_r*.564,eye_z+.21*eye_r),
             (.162*eye_r,.087*eye_r,.162*eye_r),p["ivory"],8,4)
        lip_x = .385 if name=="Pike" else .427
        cord([(x,s*(surface(x,z)+.001),z) for x,z in [(lip_x,-.023),(.463,-.016),
              (.488,-.009),(.497,-.002)]],.003,materials[0],5)
        base, edge = [], []
        for i in range(9):
            t = i/8
            x = gill_x-.052*t
            z = -station(x)[2]*(.1+.29*t)
            base.append((x,s*surface(x,z)*.93,z))
            edge.append((x-.074-.043*sin(pi*t),s*(surface(x,z)+.036),
                         z-.012-.02*sin(pi*t)))
        fin(base,edge,materials[6],materials[0],.002)
        base, edge = [], []
        for i in range(7):
            x = gill_x-.046-.046*i/6
            z = -station(x)[2]*.88
            base.append((x,s*.016,z))
            edge.append((x-.055-.014*sin(pi*i/6),s*.035,z-.045-.018*sin(pi*i/6)))
        fin(base,edge,materials[5],materials[6],.0016)
