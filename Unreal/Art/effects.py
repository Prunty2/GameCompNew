"""Graded water grid, curved wake strips, fine fishing line and air beads."""
import bpy
from math import sin


def build(name):
    if name == "Bubble":
        bpy.ops.mesh.primitive_ico_sphere_add(subdivisions=2, radius=0.025)
        bpy.ops.object.shade_smooth()
        return
    if name == "Line":
        bpy.ops.mesh.primitive_cylinder_add(vertices=8, radius=0.009, depth=1)
        return
    vertices, faces = [], []
    if name == "Skylight":
        # Bend the distant scattering surface into the ceiling so no horizon
        # cuts through the water column at the far edge of the seabed.
        for x, z in [(-6,.16), (5,.16), (11,.1), (15,-.7), (17,-2), (18,-5), (18,-13)]:
            i = len(vertices)
            vertices.extend([(x, -26, z), (x, 26, z)])
            if i:
                faces.append((i-2, i-1, i+1, i))
    elif name == "Water":
        # Dense in the playable area. Wider intervals beyond the shore.
        coords = [i * 0.83 + (1 if i > 0 else -1) * max(0, abs(i) - 175)**2 * 0.86
                  for i in range(-204, 205)]
        size = len(coords)
        for y, vy in enumerate(coords):
            for x, vx in enumerate(coords):
                i = len(vertices)
                vertices.append((vx, vy, 0))
                if x and y:
                    faces.append((i - size - 1, i - size, i, i - 1))
    else:
        for sign in [-1, 1]:
            for j in range(61):
                t = j / 60
                for k in range(4):
                    side = 0.2 + 1.56 * min(t * 4, 1) + 3.3 * t
                    width = (k - 1.5) * (0.06 + 0.55 * t) * (1 + .28*sin(33*t+sign) + .18*sin(71*t))
                    vertices.append((3.54 - 18 * t, sign * (side + width), 0.09))
                    i = len(vertices) - 1
                    if j and k:
                        faces.append((i-5, i-4, i, i-1))
    mesh = bpy.data.meshes.new(name)
    mesh.from_pydata(vertices, [], faces)
    bpy.context.collection.objects.link(bpy.data.objects.new(name, mesh))
