"""Build cooked PBR shaders from the custom Blender corner attributes in UE."""
from pathlib import Path

import os
import sys

import unreal as u

root = Path(u.Paths.convert_relative_path_to_full(u.Paths.project_dir()))
sys.path.insert(0, str(root / "Art"))
import sea

assets = u.AssetToolsHelpers.get_asset_tools()
lib = u.EditorAssetLibrary
edit = u.MaterialEditingLibrary
folder = "/Game/Sound"
lib.make_directory(folder)


def node(kind, x, y, **values):
    n = edit.create_material_expression(material, getattr(u, "MaterialExpression" + kind), x, y)
    for k, v in values.items():
        n.set_editor_property(k, v)
    return n


def output(prop, code, **inputs):
    custom_inputs = []
    for key in inputs:
        pin = u.CustomInput()
        pin.set_editor_property("input_name", key)
        custom_inputs.append(pin)
    scalar = prop in {"METALLIC", "ROUGHNESS", "OPACITY_MASK", "AMBIENT_OCCLUSION", "SPECULAR", "OPACITY"}
    result = node("Custom", -480, 210 * len(outputs), description=prop.title(), code=code,
                  output_type=getattr(u.CustomMaterialOutputType, "CMOT_FLOAT1" if scalar else "CMOT_FLOAT3"),
                  inputs=custom_inputs)
    for key, value in inputs.items():
        if not edit.connect_material_expressions(value, "", result, key):
            raise RuntimeError("Unable to wire " + key)
    if not edit.connect_material_property(result, "", getattr(u.MaterialProperty, "MP_" + prop)):
        raise RuntimeError("Unable to connect " + prop)
    outputs.append(result)


for name in ("M_Paint", "M_Scale", "M_Shore", "M_Sea", "M_Foam", "M_Cord", "M_Air", "M_Bed", "M_Depth"):
    if os.environ.get("FSHING_SHADER") and name not in os.environ["FSHING_SHADER"].split("+"):
        continue
    path = folder + "/" + name
    material = lib.load_asset(path) if lib.does_asset_exist(path) else assets.create_asset(
        name, folder, u.Material, u.MaterialFactoryNew())
    if name == "M_Sea":
        material.set_editor_property("shading_model", u.MaterialShadingModel.MSM_DEFAULT_LIT)
    edit.delete_all_material_expressions(material)
    material.set_editor_property("used_with_instanced_static_meshes", name in ("M_Paint", "M_Foam"))
    outputs = []
    plan = node("TextureCoordinate", -1250, 0, coordinate_index=2)
    time = node("Time", -1250, 250)
    if name == "M_Depth":
        material.set_editor_property("two_sided", True)
        material.set_editor_property("shading_model", u.MaterialShadingModel.MSM_UNLIT)
        output("EMISSIVE_COLOR", sea.depth, uv=plan,
               level=node("TextureCoordinate", -1250, 540, coordinate_index=1), t=time)
    elif name == "M_Sea":
        material.set_editor_property("tangent_space_normal", False)
        material.set_editor_property("two_sided", False)
        water = node("SingleLayerWaterMaterialOutput", -70, 1350)
        # Per-centimetre coefficients. Blue-green light travels farther than
        # red. The material transmits the lit, shadowed floor and pier piles.
        for index, (key, value) in enumerate((
                ("ScatteringCoefficients", (.00027, .00085, .00117)),
                ("AbsorptionCoefficients", (.0037, .00122, .00071)),
                ("PhaseG", .18), ("ColorScaleBehindWater", (1.05, 1.13, 1.08)))):
            const = node("Constant", -390, 1300+130*index, r=value) if isinstance(value, float) else node(
                "Constant3Vector", -390, 1300+130*index, constant=u.LinearColor(*value, 1))
            if not edit.connect_material_expressions(const, "", water, key):
                raise RuntimeError("Unable to wire "+key)
        material.set_editor_property("shading_model", u.MaterialShadingModel.MSM_SINGLE_LAYER_WATER)
        params = dict(uv=plan, origin=node("VectorParameter", -1250, 530, parameter_name="OceanOrigin"),
                      waterField=node("TextureObjectParameter", -1250, 760, parameter_name="HullField",
                                      texture=lib.load_asset("/Engine/EngineResources/Black")))
        shared = sea.sample + sea.mode_sum(root)
        output("WORLD_POSITION_OFFSET", shared+sea.displace, **params)
        output("NORMAL", sea.noise+shared+sea.normal, **params)
        bubbles = sea.noise+sea.sample+sea.aeration
        output("BASE_COLOR", "return float3(.63,.82,.79);")
        output("OPACITY", bubbles+"return .005+.95*foam;", **params)
        output("ROUGHNESS", sea.sample + """
float footprint = max(length(ddx(uv)),length(ddy(uv)));
return .104 + .103*smoothstep(.048,.34,footprint)+.30*trail.a*extent;
""", **params)
        output("SPECULAR", "return .255;")
        # An ambient term for the multiple scattering lost in the one-layer
        # approximation. Keep light in the water beneath the boat at noon.
        output("EMISSIVE_COLOR", """
return float3(.0024,.016,.022)*(.17+.83*sun);
""", sun=node("ScalarParameter", -1250, 1030, parameter_name="Daylight", default_value=1.))
    elif name == "M_Foam":
        material.set_editor_property("blend_mode", u.BlendMode.BLEND_OPAQUE)
        output("BASE_COLOR", "return float3(.52,.76,.76);")
        output("ROUGHNESS", "return .29;")
        output("EMISSIVE_COLOR", "return float3(.09,.145,.15);")
    elif name in ("M_Cord", "M_Air"):
        output("BASE_COLOR", "return float3(.54,.72,.68);")
        output("EMISSIVE_COLOR", "return float3(.15,.31,.29);")
        output("ROUGHNESS", "return .10;")
    else:
        base = node("VertexColor", -1250, 540)
        pbr = node("TextureCoordinate", -1250, 800, coordinate_index=0)
        level = node("TextureCoordinate", -1250, 1080, coordinate_index=1)
        output("BASE_COLOR", sea.weather, plan=plan, level=level, base=base, rm=pbr)
        output("METALLIC", "return saturate(rm.y);", rm=pbr)
        output("ROUGHNESS", sea.roughness, rm=pbr, uv=plan, level=level)
        if name == "M_Shore":
            output("WORLD_POSITION_OFFSET", """
float current = sin(dot(uv,float2(1.072,.436))-t*1.58) + .46*cos(uv.y*1.76+t*1.82);
return float3(9.,4.,-1.)*level.x*current;
""", uv=plan, level=level, t=time)
            output("EMISSIVE_COLOR", sea.noise + """
float wet = smoothstep(-.25,1.25,-level.y)*(1.-smoothstep(3.,7.,-level.y));
float2 q = uv*.91 + field.slope(uv*.44-t*.15)*.26;
float a = field.n(q*1.8+t*.35);
float b = field.n(field.turn(q)*2.49-t*.28);
float net = 1.-smoothstep(.006,.088,abs(a-b));
return base.rgb*wet*net*float3(.12,.29,.32);
""", uv=plan, level=level, t=time, base=base)
        elif name == "M_Bed":
            output("EMISSIVE_COLOR", sea.noise + """
float2 q = uv + .16*field.slope(uv*.64+t*.26);
float2 shift = field.slope(q*.53+t*.17);
float net = abs(field.n(q*1.5+shift*.38+t*.24)-field.n(field.turn(q)*2.3-t*.24));
float lens = (.32+.67*field.n(q*1.35+t*.3))*(1.-smoothstep(.006,.097,net));
return base.rgb*(float3(.11,.29,.36)+.31*lens);
""", uv=plan, t=time, base=base)
        elif name == "M_Scale":
            output("EMISSIVE_COLOR", "return base.rgb*(.56+min(8.,level.x));", base=base, level=level)
        else:
            output("EMISSIVE_COLOR", "return base.rgb * min(12.,level.x);", base=base, level=level)
        if name == "M_Scale":
            output("WORLD_POSITION_OFFSET", """
float amp = pow(saturate(.48 - uv.x),2.);
return float3(0.,amp * 8.*sin(9.*t+6.*uv.x),0.);
""", uv=plan, t=time)
    edit.recompile_material(material)
    if not lib.save_loaded_asset(material, False):
        raise RuntimeError("Cannot save " + name)
    u.log("FSHING shader " + name)

if not os.environ.get("FSHING_SHADER"):
    task = u.AssetImportTask()
    task.set_editor_property("automated", True)
    task.set_editor_property("replace_existing", True)
    task.set_editor_property("save", True)
    task.set_editor_property("filename", str(root.parent / "src" / "assets" / "fshing-wordmark.png"))
    task.set_editor_property("destination_path", folder)
    task.set_editor_property("destination_name", "Wordmark")
    assets.import_asset_tasks([task])
    if not lib.does_asset_exist(folder + "/Wordmark"):
        raise RuntimeError("Missing FSHING wordmark")

    logo = lib.load_asset(folder + "/Wordmark")
    logo.set_editor_property("never_stream", True)
    logo.set_editor_property("compression_settings", u.TextureCompressionSettings.TC_EDITOR_ICON)
    lib.save_loaded_asset(logo, False)
