"""Common surface noise and the GPU side of the swell and wake simulation."""
import math
import re


# Value noise on a rotated lattice, with continuous first derivatives.
noise = """
struct Field {
  float hash(float2 p) {
    float3 q = frac(float3(p.xyx)*float3(.1031,.1030,.0973));
    q += dot(q, q.yzx + 33.33);
    return frac((q.x + q.y)*q.z);
  }
  float n(float2 p) {
    float2 a = floor(p);
    float2 f = frac(p);
    float2 u = f*f*(3.-2.*f);
    return lerp(lerp(hash(a),hash(a+float2(1,0)),u.x),
                lerp(hash(a+float2(0,1)),hash(a+1.),u.x),u.y);
  }
  float2 turn(float2 v) {
    return float2(.8*v.x-.6*v.y,.6*v.x+.8*v.y);
  }
  float2 inverseTurn(float2 v) {
    return float2(.8*v.x+.6*v.y,-.6*v.x+.8*v.y);
  }
  float2 slope(float2 p) {
    float2 a = floor(p);
    float2 f = frac(p);
    float2 u = f*f*(3.-2.*f);
    float b = hash(a), c = hash(a+float2(1,0)), d = hash(a+float2(0,1)), e = hash(a+1.);
    return 6.*f*(1.-f)*(float2(c-b,d-b)+(b-c-d+e)*u.yx);
  }
};
Field field;
"""

# The simulation grid is 320 cells across. UVs are in metres relative
# to the nearest 15 cm world cell. The field is linear, never gamma encoded.
sample = """
float2 p = uv + origin.xy;
float t = origin.z;
float2 localUV = (uv/.15+160.5)/320.;
float4 trail = Texture2DSampleLevel(waterField,waterFieldSampler,saturate(localUV),0);
float extent = saturate((23.7-max(abs(uv.x),abs(uv.y)))*.36);
"""


def mode_sum(root):
    source = (root / "Source/Fshing/Swell.h").read_text()
    modes = re.findall(r"^  \{([\d. ,\-]+)\},", source, re.MULTILINE)
    assert len(modes) == 8
    code = "float height = 0.; float2 gradient = float2(0.,0.);\n"
    for mode in modes:
        x, y, amp, start = map(float, mode.split(","))
        frequency = math.sqrt(9.81*math.hypot(x, y))
        code += f"""{{ float2 k = float2({x},{y});
  float angle = dot(p,k)-{frequency:.9f}*t+{start};
  height += {amp}*sin(angle);
  gradient += {amp}*k*cos(angle); }}
"""
    return code


displace = """
height += (trail.r*255.-128.)*(.5/127.)*extent;
return float3(0.,0.,height*100.);
"""
normal = """
gradient += (trail.gb*255.-128.)*(1./127.)*extent;
// Cross-seas and capillary waves. Filter each band at its pixel footprint.
float pixel = max(length(ddx(p)),length(ddy(p)));
float2 q = field.turn(p)*float2(1.32,2.59) - t*float2(.58,1.07);
q += .66*field.slope(p*.47-t*.28);
float2 fine = field.slope(q)*.069;
fine += field.inverseTurn(field.slope(field.turn(q)*2.13+t*.83))*.057*saturate(1.-pixel*4.);
fine += field.slope(field.turn(q*4.75)-float2(.65,.75)*t)*.033*saturate(1.-pixel*9.);
fine += field.slope(q*11.1+t*1.4)*.025*saturate(1.-pixel*20.);
gradient += field.inverseTurn(fine)*saturate(1.-pixel*.92);
return normalize(float3(-gradient,1.));
"""
aeration = """
float2 drift = p + .21*field.slope(p*1.2-t*.37);
float churn = field.n(drift*1.44 + float2(.13,-.44)*t);
float froth = .54*field.n(drift*4.2+t*.43) + .30*field.n(field.turn(drift)*13.7-t*.56)
            + .16*field.n(drift*32.+t*.55);
float foam = smoothstep(.22,.98,trail.a*extent*(.03+1.25*froth+.47*churn));
foam *= .58+.42*smoothstep(.31,.68,froth);
"""

weather = noise + """
// Object-local coordinates move with the fittings and the boat. Keep
// glass and polished metals clean. Limit salt to the splash zone.
float3 p = float3(plan,level.y);
float2 q = float2(p.x + .37*p.z, p.y + .89*p.z);
float mineral = smoothstep(.52,.88,rm.x);
float bloom = field.n(q*1.63)+.55*field.n(field.turn(q)*4.32)-.775;
float pits = field.n(field.turn(q)*28.3 + float2(.5,.2)*bloom)-.5;
float salt = smoothstep(.23,.67,bloom+.18*pits) * (1.-smoothstep(.13,1.9,abs(p.z)));
float wet = (1.-smoothstep(-.03,.37,p.z+.12*bloom))*mineral;
float keep = saturate(1.-level.x);
float variation = (bloom*(.095+.23*mineral)+pits*(.043+.07*mineral)-.22*wet)*keep;
return base.rgb * (1.+variation) + float3(.032,.037,.034)*salt*keep*smoothstep(.2,.5,rm.x);
"""

roughness = noise + """
float2 p = uv + level.y*float2(.31,.92);
float fleck = field.n(p*3.7)*.64 + field.n(field.turn(p)*17.9)*.36;
return clamp(rm.x + (fleck-.5)*.125,.075,.99);
"""

depth = noise + """
float z = level.y;
float surface = saturate(1.+z/8.);
float2 p = float2(uv.y+z*.48,uv.x+z*.28);
float2 q = p*.58 + .16*field.slope(p*.41+t*.09);
// Coherent shafts descend at the same inclination as the surface light.
// Ripples expose patches of refracted sky between opaque grazing reflections.
float2 beam = float2(uv.y + z*.43,uv.x*.085);
float shafts = pow(field.n(beam*.51+t*.083),2.) * (.35+.65*field.n(beam*2.25-t*.08));
float2 slope = field.slope(q*float2(1.6,3.8)-t*.45);
slope += .43*field.slope(field.turn(q)*6.4+t*.53);
slope += .21*field.slope(q*14.2-t*.62);
float openSky = smoothstep(-.04,.77,slope.y*.48 + slope.x*.21+.14);
float ribbon = pow(saturate(dot(slope,float2(.45,.65))),5.);
float rim = smoothstep(-1.68,.16,z)*(1.-smoothstep(3.,15.,uv.x));
float3 water = lerp(float3(.002,.015,.031),float3(.005,.104,.151),surface*surface);
return water + float3(.25,.74,.72)*surface*surface*(.43*shafts + rim*(.089+.43*openSky))
       + float3(.54,.83,.82)*rim*ribbon*.62;
"""
