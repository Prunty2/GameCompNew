"""Build cooked PBR shaders from the custom Blender corner attributes in UE."""
from pathlib import Path

import unreal as u

root = Path(u.Paths.convert_relative_path_to_full(u.Paths.project_dir()))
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
    scalar = prop in {"METALLIC", "ROUGHNESS", "OPACITY_MASK", "AMBIENT_OCCLUSION", "SPECULAR"}
    result = node("Custom", -480, 210 * len(outputs), description=prop.title(), code=code,
                  output_type=getattr(u.CustomMaterialOutputType, "CMOT_FLOAT1" if scalar else "CMOT_FLOAT3"),
                  inputs=custom_inputs)
    for key, value in inputs.items():
        if not edit.connect_material_expressions(value, "", result, key):
            raise RuntimeError("Unable to wire " + key)
    if not edit.connect_material_property(result, "", getattr(u.MaterialProperty, "MP_" + prop)):
        raise RuntimeError("Unable to connect " + prop)
    outputs.append(result)


# The same phase drives displacement and the macro normal. Smaller wind
# ripples affect the reflected sky without requiring a centimetre mesh.
waves = """
float2 p = uv;
float a = dot(p,float2(0.83,0.51))+t*1.25;
float b = dot(p,float2(-0.46,1.39))+t*1.5;
float c = dot(p,float2(2.36,0.72))-t*1.94;
"""
displace = waves + """
return float3(0.,0.,5.2*sin(a)+3.2*sin(b)+1.7*sin(c));
"""
normal = waves + """
float2 n = cos(a)*float2(.043,.026)+cos(b)*float2(-.015,.044)
         +cos(c)*float2(.040,.012);
p += .22*float2(sin(.9*p.y+.22*p.x-.43*t),cos(1.23*p.x-.66*p.y+.7*t));
float phase = 2.*sin(p.x*3.1+p.y*1.7+t)+1.3*cos(p.y*5.3-t*1.15);
n += float2(.030,.064)*sin(dot(p,float2(5.5,11.4))+phase+t*2.3);
n += float2(.025,-.020)*cos(dot(p,float2(15.3,-12.1))+phase*2.-t*3.7);
n += float2(.012,.026)*sin(dot(p,float2(11.8,35.6))+2.3*phase+t*4.2);
return normalize(float3(-n,1.));
"""
weather = """
float3 p = float3(plan,level.y);
float grain = sin(51.*p.z + 0.9*sin(p.x*7.+p.y)+sin(33.*p.y+19.*p.x));
float wear = sin(dot(p,float3(13.,17.,30.)) + 2.*grain) *
             sin(dot(p,float3(28.,12.,17.)) + sin(48.*p.z));
float salt = smoothstep(.74,.98,wear)*(1.-saturate(level.y*.24));
return base.rgb * (.97 + .055*grain + .058*wear) + .068*salt;
"""
for name in ("M_Paint", "M_Scale", "M_Sea", "M_Foam", "M_Cord", "M_Air", "M_Bed", "M_Depth"):
    path = folder + "/" + name
    material = lib.load_asset(path) if lib.does_asset_exist(path) else assets.create_asset(
        name, folder, u.Material, u.MaterialFactoryNew())
    edit.delete_all_material_expressions(material)
    material.set_editor_property("used_with_instanced_static_meshes", name == "M_Paint")
    outputs = []
    plan = node("TextureCoordinate", -1250, 0, coordinate_index=2)
    time = node("Time", -1250, 250)
    if name == "M_Depth":
        material.set_editor_property("two_sided", True)
        material.set_editor_property("shading_model", u.MaterialShadingModel.MSM_UNLIT)
        output("EMISSIVE_COLOR", """
float z = level.y;
float2 xy = uv;
float depth = saturate(1.0 + z / 8.);
float shaft = xy.y*.87 + z*.44 + t*.16;
float haze = .4 + .21*cos(shaft) + .26*sin(shaft*3.+.46*sin(3.2*shaft+t*.5));
float stripes = pow(abs(sin(shaft*1.78 + .58*sin(shaft*3.9+t*.2))), 12.);
float sky = smoothstep(-1.4,0.13,z);
float2 q = xy + .33 * float2(sin(2.23*xy.y+.31*t+xy.x),cos(1.2*xy.x+xy.y-.45*t));
float wave = sin(5.*q.x+2.*q.y+t+sin(q.y*3.-t))+sin(8.*q.x-q.y-t*.82);
float rim = (1.-smoothstep(1.5,12.,xy.x)) * (.68+.32*cos(.28*xy.y));
float caustic = pow(abs(wave*.5), 4.);
float scatter = (.22*haze + .16*stripes) * depth*depth;
return lerp(float3(.002,.018,.029),float3(.009,.097,.116), depth*depth)
     + float3(.38,.87,.83) * scatter + float3(.85,.99,.87) * sky * rim * (.075 + .96*caustic);
""", uv=plan, level=node("TextureCoordinate", -1250, 540, coordinate_index=1), t=time)
    elif name in ("M_Sea", "M_Foam"):
        material.set_editor_property("tangent_space_normal", False)
        material.set_editor_property("two_sided", True)
        output("NORMAL", normal, uv=plan, t=time)
        if name == "M_Sea":
            output("WORLD_POSITION_OFFSET", displace, uv=plan, t=time)
            output("BASE_COLOR", waves + """
float tint = .45+.17*sin(a*.4)+.13*sin(b*.35)+.07*sin(c*.25);
return lerp(float3(.005,.035,.064), float3(.018,.154,.165), tint);
""", uv=plan, t=time)
            output("ROUGHNESS", "return .155+.04*sin(uv.y*1.2+t);", uv=plan, t=time)
            output("SPECULAR", "return .34;")
        else:
            material.set_editor_property("blend_mode", u.BlendMode.BLEND_MASKED)
            output("ROUGHNESS", "return .65;")
            output("BASE_COLOR", "return float3(.55,.78,.76);")
            output("OPACITY_MASK", """
float age = saturate((3.54-uv.x)/18.);
float2 q = uv + float2(6.9*t,.06*cos(6.*t+uv.x*4.));
float cells = sin(21.*q.y+4.*cos(4.*q.x)+sin(9.*q.y+q.x));
float spray = cos(17.*q.x+32.*q.y+cells)+cos(39.*q.y-21.*q.x+3.*sin(7.*q.x));
float fray = smoothstep(.1,.94,age);
return smoothstep(-.3,.42,spray*.66+cells*.60 + 1.12 - 3.0*fray);
""", uv=plan, t=time)
    elif name in ("M_Cord", "M_Air"):
        output("BASE_COLOR", "return float3(.54,.72,.68);")
        output("EMISSIVE_COLOR", "return float3(.15,.31,.29);")
        output("ROUGHNESS", "return .10;")
    else:
        base = node("VertexColor", -1250, 540)
        pbr = node("TextureCoordinate", -1250, 800, coordinate_index=0)
        level = node("TextureCoordinate", -1250, 1080, coordinate_index=1)
        output("BASE_COLOR", weather, plan=plan, level=level, base=base)
        output("METALLIC", "return saturate(rm.y);", rm=pbr)
        output("ROUGHNESS", "return clamp(rm.x+.038*sin(43.*uv.x+61.*uv.y),.08,.99);", rm=pbr, uv=plan)
        if name == "M_Bed":
            output("EMISSIVE_COLOR", """
float glint = sin(uv.x*3.+sin(uv.y*2.+t))+cos(uv.y*3.4+sin(uv.x*2.+.8*t));
return base.rgb*(float3(.12,.32,.38) + .32*pow(abs(glint*.5),7.));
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
