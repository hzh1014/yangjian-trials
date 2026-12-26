"""Create original river shrine materials with UE's Python editor commandlet.
Only writes to /Game/YangJian/River. Existing packages are never replaced.
"""
import unreal as u

FOLDER = "/Game/YangJian/River"
assets = u.EditorAssetLibrary
edit = u.MaterialEditingLibrary
mp = u.MaterialProperty
out = u.CustomMaterialOutputType
world = u.MaterialExpressionWorldPosition
t = u.MaterialExpressionTime
view = u.MaterialExpressionCameraVectorWS
paint = u.MaterialExpressionVertexColor
uv = u.MaterialExpressionTextureCoordinate


def set_props(obj, **settings):
    for key, value in settings.items():
        obj.set_editor_property(key, value)
    return obj


def material(label, sources, color, *, emissive=None, opacity=None, rough=None, spec=.12):
    name = "M_River_" + label
    if assets.does_asset_exist(FOLDER + "/" + name):
        u.log("Using existing " + name)
        return
    mat = u.AssetToolsHelpers.get_asset_tools().create_asset(name, FOLDER, u.Material, u.MaterialFactoryNew())
    if not mat:
        raise RuntimeError(name)
    if rough is None:
        set_props(mat, shading_model=u.MaterialShadingModel.MSM_UNLIT, two_sided=True)
    if opacity:
        set_props(mat, blend_mode=u.BlendMode.BLEND_TRANSLUCENT)

    def node(cls, x, y):
        return edit.create_material_expression(mat, cls, x, y)

    inputs = {}
    for i, (key, source) in enumerate(sources.items()):
        y = i*168
        if isinstance(source, float):
            inputs[key] = set_props(node(u.MaterialExpressionScalarParameter, -1060, y),
                                    parameter_name=key, default_value=source)
        elif isinstance(source, str):
            inputs[key] = inputs[source]
        else:
            inputs[key] = node(source, -1060, y)

    def write(value, output, y, size=out.CMOT_FLOAT3):
        if isinstance(value, float):
            result = set_props(node(u.MaterialExpressionConstant, -330, y), r=value)
        else:
            pins = [set_props(u.CustomInput(), input_name=key) for key in inputs]
            result = set_props(node(u.MaterialExpressionCustom, -640, y),
                               inputs=pins, code=value, output_type=size)
            for key, src in inputs.items():
                if not edit.connect_material_expressions(src, "A" if key=="GlowMask" else "", result, key):
                    raise RuntimeError(name + " input " + key)
        if not edit.connect_material_property(result, "", output):
            raise RuntimeError(name + " output " + str(output))

    write(color, mp.MP_BASE_COLOR if rough is not None else mp.MP_EMISSIVE_COLOR, 0)
    if rough is not None:
        write(rough, mp.MP_ROUGHNESS, 410, out.CMOT_FLOAT1)
        write(spec, mp.MP_SPECULAR, 650, out.CMOT_FLOAT1)
    if emissive:
        write(emissive, mp.MP_EMISSIVE_COLOR, 870)
    if opacity:
        write(opacity, mp.MP_OPACITY, 520, out.CMOT_FLOAT1)
    edit.recompile_material(mat)
    if not assets.save_loaded_asset(mat):
        raise RuntimeError("Failed to save "+name)
    u.log("Saved river material " + name)


noise = """
struct RiverGrain {
    float hash(float2 p) {
        float3 v=frac(p.xyx*float3(.1031,.1030,.0973));
        v+=dot(v,v.yzx+33.33);
        return frac((v.x+v.y)*v.z);
    }
    float n(float2 p) {
        float2 i=floor(p), f=frac(p);
        f=f*f*(3-2*f);
        return lerp(lerp(hash(i),hash(i+float2(1,0)),f.x),
                    lerp(hash(i+float2(0,1)),hash(i+1),f.x),f.y);
    }
    float ink(float2 p) {
        return .55*n(p)+.28*n(p*2.05)+.12*n(p*4.3)+.05*n(p*9.4);
    }
};
RiverGrain g;
"""
# Hand-hewn radial paving and an oxidised bronze, eight-part water seal.
material("Paving", dict(PosWS=world, ClockSec=t), noise+"""
float2 p=PosWS.xy;
float r=max(.01,length(p)), a=atan2(p.y,p.x+.0001);
float grit=g.n(p*.57);
float wear=g.ink(p*.019);
float2 br=p/float2(142.,75.);
br.x+=floor(br.y)*.5;
float2 seams=(.5-abs(frac(br)-.5))*float2(142,75);
float gap=min(seams.x,seams.y);
float slab=g.hash(floor(br));
float circle=floor(r/90);
float count=8.*min(5.,circle+1.);
float2 wedge=float2(a*count/6.283185+circle*.5,r/90.);
float2 border=(.5-abs(frac(wedge)-.5))*float2(r*6.283185/count,90.);
if (r<540) {
    gap=min(border.x,border.y);
    slab=g.hash(floor(wedge));
}
float patina=.62+.22*slab+.55*wear+.19*grit;
float2 curl=p*.008+float2(19.,13.);
float vein=abs(g.ink(curl+wear*.38)-.525);
patina+=.20*(1.-smoothstep(.002,.013,vein));
float3 wet=float3(.029,.068,.083), dry=float3(.078,.134,.145);
float3 c=lerp(wet,dry,smoothstep(.21,.74,wear))*patina;
c*=.25+.75*smoothstep(.15,2.+2.*grit,gap);
c+=.027*smoothstep(1.,2.,gap)*(1.-smoothstep(2.,3.8,gap));
float d=min(min(abs(r-108.),abs(r-132.)),min(abs(r-482.),abs(r-536.)));
d=min(d,min(abs(r-876.),abs(r-918.)));
float inlay=1.-smoothstep(1.35,2.35,d);
float seal=abs(frac(a*12./6.283185)-.5);
float petal=abs(r-(226.+105.*cos(seal*6.283185)));
inlay=max(inlay,(1.-smoothstep(1.5,3.,petal))*.55);
float vv=abs(r-509.);
float theme=abs(frac(a*96./6.283185)-.5);
float chain=abs(vv-34.*theme);
inlay=max(inlay,1.-smoothstep(1.2,2.1,chain));
float2 drops=p*.014;
float2 seed=floor(drops);
float timer=frac(ClockSec*1.28+g.hash(seed));
float rr=length(frac(drops)-.5);
float ripple=(1.-smoothstep(.004,.024,abs(rr-timer*.435)))*(1.-timer);
c+=float3(.04,.115,.13)*ripple*step(.79,g.hash(seed+21.));
float3 metal=lerp(float3(.049,.16,.153),float3(.37,.21,.069),smoothstep(.33,.57,wear));
return lerp(c,metal*patina,inlay);
""", rough=.71, spec=.095)

material("Masonry", dict(PosWS=world, Pigment=paint, GlowMask="Pigment"), noise+"""
float2 q=PosWS.xy+float2(.36,.73)*PosWS.z;
float shade=.39+.61*g.ink(q*.021)+.23*g.n(q*.23);
return Pigment.rgb*shade;
""", emissive="return Pigment.rgb*GlowMask*2.35;", rough=.79, spec=.13)

# Unlit moonlit backdrop isolated to the separate arena.
material("NightSky", dict(ViewRay=view, ClockSec=t), noise+"""
float3 d=-normalize(ViewRay);
float2 az=normalize(d.xy+.0001);
float h=d.z;
float3 mist=float3(.15,.30,.395);
float3 c=lerp(mist,float3(.004,.013,.041),smoothstep(-.035,.34,h));
float2 vapor=d.xy/(.36+max(0.,h))*float2(2.9,4.5);
float clouds=g.ink(vapor+ClockSec*.005);
float3 m=normalize(float3(.74,-.67,.104));
float mu=length(d-m);
c+=float3(.25,.37,.43)*exp(-mu*7);
float lunar=1.-smoothstep(.067,.069,mu);
float smudge=.62+.38*g.ink(d.xy*61.);
c+=float3(2.6,2.35,1.72)*lunar*smudge;
c=lerp(c,c*.41+float3(.017,.040,.056),smoothstep(.43,.77,clouds)*.76);
for (int j=0;j<4;++j) {
    float2 v=az*(9.+4.*j)+j*32.;
    float ridge=.015-.05*j+.123*g.n(v)+.052*g.n(v*5.)+.017*g.n(v*19.);
    ridge-=.08*exp(-mu*mu*21.);
    float3 tint=lerp(float3(.009,.033,.061),mist,.58-.155*j);
    c=lerp(c,tint+.14*saturate((ridge-h)*8.),smoothstep(-.002,.002,ridge-h));
}
return c;
""")

material("Water", dict(PosWS=world, ViewRay=view, ClockSec=t), noise+"""
float2 p=PosWS.xy*float2(.013,.029);
float2 drift=float2(.27,-.41)*ClockSec;
float swell=g.ink(p*.32+drift*.30);
float wave=g.n(p+drift+swell*1.9);
float rill=abs(g.n(p*2.25-drift*1.1+wave)-.53);
float sheen=pow(1.-saturate(abs(ViewRay.z)),3.);
float moon=pow(saturate(dot(normalize(-ViewRay.xy+.001),float2(.74,-.67))),46.);
float3 c=lerp(float3(.005,.023,.038),float3(.036,.144,.173),swell*.58+wave*.42);
c+=float3(.05,.11,.13)*sheen;
c+=float3(.18,.38,.44)*(1.-smoothstep(.01,.052,rill))*smoothstep(.38,.78,wave)*(.34+moon*4.);
return c;
""")
# A fixed rim matches the collision radius. A second band sweeps toward it in game time.
seal = """
float2 q=MapUV*2.-1.;
float r=length(q);
float a=atan2(q.y,q.x+.0001);
float span=1.-Inner;
float edge=min(1.-r,r-Inner);
float rim=1.-smoothstep(.005,.016,edge);
float ticks=smoothstep(.6,.9,cos(a*32.))*step(.927,r);
float sweep=Inner+span*Beat;
float front=1.-smoothstep(.005,.028,abs(sweep-r));
float ring=1.-smoothstep(.015,.07,abs(sweep-r));
float wakes=step(.56,cos(r*63.-Beat*10.+.24*sin(a*8.)))*.10;
float hit=smoothstep(.77,1.,Beat);
"""
material("Seal", dict(MapUV=uv, Inner=0., Beat=0.), seal+"""
float3 base=lerp(float3(.55,.044,.008),float3(1.6,.125,.01),hit);
return base+float3(2.4,.86,.087)*(rim+front*.59+ticks*.6)+float3(.46,.17,.028)*ring;
""", opacity=seal+"""
return smoothstep(0.,.006,edge)*saturate(.245+.27*hit+ring*.44+rim*.94+ticks*.64+wakes);
""")
# Each water ribbon has UV.y=0 at the base. The life curve and colour are per event.
plume = noise+"""
float2 q=MapUV;
float2 advect=float2(q.x*4.,q.y*2.2-Life*3.7);
float swash=g.ink(advect);
float chop=g.n(q*float2(26,12)-float2(.0,Life*8.));
float h=q.y+.30*(swash-.5)+.075*(chop-.5);
float crest=.64+.13*sin(q.x*11.+Life*6.)+.22*swash;
"""
material("Spindrift", dict(MapUV=uv, Life=.5, ZView=u.MaterialExpressionPixelDepth), plume+"""
float foam=smoothstep(crest-.12,crest,h)+.4*smoothstep(.52,.7,swash);
return lerp(float3(.016,.21,.32),float3(.33,1.6,1.9),saturate(foam))+.27*chop;
""", opacity=plume+"""
float mask=1.-smoothstep(crest-.035,crest+.055,h);
float outline=1.-smoothstep(.025,.102,abs(crest-h));
float fade=1.-smoothstep(.5,1.,Life);
float front=smoothstep(140.,555.,ZView);
return saturate(mask*(.16+.43*swash)+outline*.52)*fade*lerp(.036,.88,front*front);
""")

# Weathered boards, split seams and copper fasteners of the ferry landing.
material("Pier", dict(PosWS=world, ClockSec=t), noise+"""
float2 p=PosWS.xy;
float row=floor(p.x/32.);
float2 q=float2(p.x,p.y+192.*fmod(abs(row),2.));
float2 size=float2(32.,384.);
float2 id=floor(q/size);
float2 local=frac(q/size)*size;
float2 edge=min(local,size-local);
float joint=min(edge.x,edge.y*.84);
float seed=g.hash(id);
float knots=g.n(float2(q.y*.014,row));
float fiber=p.x+knots*3.7+g.ink(p*.021)*6.;
float weather=g.ink(p*.006);
float grain=g.ink(float2(fiber*.17,p.y*.011));
float splinter=g.n(float2(fiber*1.7,p.y*.057));
float ring=.5+.5*cos(fiber*2.35+grain*18.+seed);
float3 oak=lerp(float3(.059,.028,.015),float3(.168,.084,.041),seed*.32+grain*.59+splinter*.09);
oak*=.62+.2*ring+.42*grain;
oak=lerp(oak,float3(.071,.088,.089)*(.6+.5*grain),smoothstep(.26,.79,weather)*.86);
oak*=.16+.84*smoothstep(.25,1.3,joint);
oak+=float3(.04,.027,.016)*(1.-smoothstep(.1,.81,abs(joint-1.2)));
float nail=length(edge-float2(5.,9.));
oak=lerp(oak,float3(.235,.155,.052),1.-smoothstep(.84,1.25,nail));
float y=abs(p.y);
float band=abs(y-328.);
float inlay=min(abs(band-16.),abs(band-25.));
float wave=abs(y-328.-10.*sin(p.x*.059));
float metal=max(1.-smoothstep(1.,2.2,inlay),1.-smoothstep(.8,1.8,wave));
float3 copper=lerp(float3(.078,.184,.173),float3(.373,.178,.034),grain);
oak=lerp(oak,copper,metal*smoothstep(.7,1.8,joint));
float light=pow(saturate(cos(p.x*.01495996)),14.)*smoothstep(990.,1410.,y);
return oak+light*float3(.124,.036,.006)*(.82+.18*sin(ClockSec*3.));
""", rough=.64, spec=.115)

# A slowly turning petal seal is visible only during sight or after rekindling.
wisp = """
float2 q=MapUV*2.-1.;
float r=max(.001,length(q)), a=atan2(q.y,q.x+.0001);
float turn=a+ClockSec*.19;
float petal=.37+.285*cos(turn*6.)+.061*cos(turn*12.);
float f=abs(frac(turn*24./6.283185)-.5);
float shape=min(abs(r-.86),abs(r-.81));
shape=min(shape,abs(r-(.72+.12*f)));
shape=min(shape,min(abs(r-petal),abs(r-.27)));
float ring=1.-smoothstep(.004,.02,shape);
float halo=1.-smoothstep(.014,.085,shape);
float ripple=1.-smoothstep(.002,.031,abs(r-frac(ClockSec*.46)*.8));
"""
material("Lotus",dict(MapUV=uv,ClockSec=t,Lit=0.),wisp+"""
float3 hue=lerp(float3(.04,.79,1.),float3(1.38,.47,.054),Lit);
return hue*(1.15+ring*.9+halo*.42)+ring*.21;
""",opacity=wisp+"""
return saturate(.67*ring+.19*halo+.32*ripple+.15*(1.-smoothstep(.1,.8,r)));
""")
