"""Run with blender -b -t 4 --factory-startup -P export.py [-- Boat Rig ...]."""
import importlib
from pathlib import Path
import struct
import sys

import bpy

ROOT = Path(__file__).resolve().parent
sys.path.insert(0, str(ROOT))
OUT = ROOT / "Build"
OUT.mkdir(exist_ok=True)
GROUPS = {
    "fleet": "Boat Buoy Skipper Fishmonger Mechanic LeftLeg RightLeg Bluegill Perch Pike Snapper Kingfish Tuna Hook",
    "port": "Brindle Gloam Rig Pine Rock",
    "basin": "Coast Seabed",
    "effects": "Water Wake Line Bubble Skylight",
    "reefs": "Snags Wreck Reef Legs",
}
CORNER = struct.Struct("<I9f")
POSITION = struct.Struct("<3f")


def surface(mat):
    node = next((n for n in mat.node_tree.nodes if n.type == "BSDF_PRINCIPLED"), None) if mat and mat.use_nodes else None
    if node:
        inputs = node.inputs
        base = inputs["Base Color"].default_value[:3]
        glow = inputs["Emission Color"].default_value[:3]
        strength = inputs["Emission Strength"].default_value * max(glow)
        if strength > 0.05:
            base = [x / max(glow) for x in glow]
        return (*base, inputs["Roughness"].default_value, inputs["Metallic"].default_value, strength)
    if mat:
        return (*mat.diffuse_color[:3], mat.roughness, mat.metallic, 0)
    return (0.4, 0.4, 0.4, 0.6, 0, 0)


def write(name):
    graph = bpy.context.evaluated_depsgraph_get()
    pos, corners = bytearray(), bytearray()
    for item in bpy.context.scene.objects:
        if item.type not in {"MESH", "CURVE", "FONT", "SURFACE"} or item.hide_render:
            continue
        obj = item.evaluated_get(graph)
        mesh = obj.to_mesh()
        world = obj.matrix_world
        normals = world.to_3x3().inverted_safe().transposed()
        mesh.calc_loop_triangles()
        slots = [surface(s.material) for s in obj.material_slots] or [surface(None)]
        start = len(pos) // POSITION.size
        for vert in mesh.vertices:
            pos.extend(POSITION.pack(*((world @ vert.co) * 100)))
        # The unlit emission channel is free on Coast. Retain per-corner
        # blade flexibility in that channel without widening the bake format.
        bend = mesh.attributes.get("current") if name == "Coast" else None
        split = mesh.corner_normals
        # Numeric XYZ is preserved, Unreal's front face winding is opposite Blender's.
        order = (0, 2, 1) if world.to_3x3().determinant() > 0 else (0, 1, 2)
        for tri in mesh.loop_triangles:
            if tri.area < 1e-10:
                continue
            props = slots[min(tri.material_index, len(slots) - 1)]
            for k in order:
                n = (normals @ split[tri.loops[k]].vector).normalized()
                channels = (*props[:-1], bend.data[tri.vertices[k]].value) if bend else props
                corners.extend(CORNER.pack(start + tri.vertices[k], *n, *channels))
        obj.to_mesh_clear()
    count, tris = len(pos) // POSITION.size, len(corners) // (3 * CORNER.size)
    if not count or not tris:
        raise ValueError(f"No geometry for {name}")
    with (OUT / (name + ".mesh")).open("wb") as f:
        f.write(struct.pack("<4sII", b"FSH1", count, tris))
        f.write(pos)
        f.write(corners)
    print(f"Baked {name}: {count} vertices, {tris} triangles", flush=True)


requested = set(sys.argv[sys.argv.index("--") + 1:]) if "--" in sys.argv else set()
for module, names in GROUPS.items():
    for asset in names.split():
        if requested and asset not in requested:
            continue
        bpy.ops.wm.read_factory_settings(use_empty=True)
        importlib.import_module(module).build(asset)
        write(asset)
