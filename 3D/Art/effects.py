"""Adaptive water grid, spray, fine fishing line and air beads."""
import bpy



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
        # Snapped to a 15 cm cell at the helm. Vertices cover the wake
        # one-to-one then progressively widen beyond the interaction field.
        coords = [(1 if i >= 0 else -1) * (abs(i)*.15 + max(0, abs(i)-155)**2*.0034
                  + max(0, abs(i)-251)**3*.012) for i in range(-293, 294)]
        size = len(coords)
        for y, vy in enumerate(coords):
            for x, vx in enumerate(coords):
                i = len(vertices)
                vertices.append((vx, vy, 0))
                if x and y:
                    faces.append((i - size - 1, i - size, i, i - 1))
    elif name == "Wake":
        # One airborne bead of spray. Unreal instances, stretches and rotates
        # these along ballistic trajectories above the displaced ocean.
        bpy.ops.mesh.primitive_ico_sphere_add(subdivisions=1, radius=.018)
        for v in bpy.context.object.data.vertices:
            v.co.z *= 1.6
        bpy.ops.object.shade_smooth()
        return
    mesh = bpy.data.meshes.new(name)
    mesh.from_pydata(vertices, [], faces)
    bpy.context.collection.objects.link(bpy.data.objects.new(name, mesh))
