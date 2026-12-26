"""Build the original trial arena in UE's Python commandlet. Run only in a fresh output folder."""
import math
import random
import unreal as u

V = u.Vector
C = u.LinearColor
assets = u.EditorAssetLibrary
tools = u.AssetToolsHelpers.get_asset_tools()
level = u.get_editor_subsystem(u.LevelEditorSubsystem)
actors = u.get_editor_subsystem(u.EditorActorSubsystem)
edit = u.MaterialEditingLibrary
mp = u.MaterialProperty
path = '/Game/YangJian'
world = path + '/Maps/L_Guanjiangkou'
folder = path + '/Court'
rng = random.Random(274)
def prop(obj, **kwargs):
    for key, value in kwargs.items():
        obj.set_editor_property(key, value)
    return obj

def spawn(kind, name, pos, yaw=0, pitch=0, roll=0):
    actor = actors.spawn_actor_from_class(kind, V(*pos), u.Rotator(roll=roll, pitch=pitch, yaw=yaw))
    actor.set_actor_label(name)
    return actor

def material(name, code, inputs, lit=True, alpha=None, rough=.74):
    name = 'M_GJ_' + name
    mat = tools.create_asset(name, folder, u.Material, u.MaterialFactoryNew())
    if not mat:
        raise RuntimeError(name)
    prop(mat, used_with_instanced_static_meshes=True)
    if not lit:
        prop(mat, shading_model=u.MaterialShadingModel.MSM_UNLIT, two_sided=True)
    if alpha:
        prop(mat, blend_mode=u.BlendMode.BLEND_TRANSLUCENT)
    def node(cls, x, y):
        return edit.create_material_expression(mat, cls, x, y)
    sources = {key:node(cls, -850, i*200) for i,(key,cls) in enumerate(inputs.items())}
    def connect(text, out, size, y):
        result = node(u.MaterialExpressionCustom,-450,y)
        pins = [prop(u.CustomInput(),input_name=key) for key in sources]
        prop(result, code=text, inputs=pins, output_type=size)
        for key, source in sources.items():
            if not edit.connect_material_expressions(source,'',result,key):
                raise RuntimeError('Cannot connect '+key)
        if not edit.connect_material_property(result,'',out):
            raise RuntimeError('Cannot wire '+name)
    connect(code,mp.MP_BASE_COLOR if lit else mp.MP_EMISSIVE_COLOR,u.CustomMaterialOutputType.CMOT_FLOAT3,0)
    if alpha:
        connect(alpha,mp.MP_OPACITY,u.CustomMaterialOutputType.CMOT_FLOAT1,320)
    if lit:
        r=prop(node(u.MaterialExpressionConstant,-230,300),r=rough)
        edit.connect_material_property(r,'',mp.MP_ROUGHNESS)
    edit.recompile_material(mat)
    if not assets.save_loaded_asset(mat):
        raise RuntimeError('Cannot save '+name)
    return mat

def group(name, mesh, mat, transforms, solid=False, shadow=True):
    a = spawn(u.CourtCluster, name, (0,0,0))
    comp = a.get_component_by_class(u.InstancedStaticMeshComponent)
    comp.set_static_mesh(assets.load_asset('/Engine/BasicShapes/'+mesh))
    comp.set_material(0,mat)
    comp.set_collision_profile_name('BlockAll' if solid else 'NoCollision')
    prop(comp,cast_shadow=shadow)
    comp.add_instances(transforms,False,False)
    return comp

def tr(pos, size, yaw=0, pitch=0, roll=0):
    return u.Transform(location=V(*pos),rotation=u.Rotator(roll=roll,pitch=pitch,yaw=yaw),scale=V(*(v/100 for v in size)))

wp = {'PosWS':u.MaterialExpressionWorldPosition}

if assets.does_asset_exist(world) or assets.list_assets(folder):
    raise RuntimeError('Choose a fresh map and material folder to avoid overwriting edits')
if not level.new_level(world):
    raise RuntimeError(world)
spawn(u.PlayerStart,'South court start',(0,0,99))

noise = """
struct Grain {
 float n(float2 v) {
    float2 i=floor(v),f=frac(v);
    f=f*f*(3-2*f);
    float4 h=frac(sin((i.x+float4(0,1,0,1))*127.1+(i.y+float4(0,0,1,1))*311.7)*43758.54);
    return lerp(lerp(h.x,h.y,f.x),lerp(h.z,h.w,f.x),f.y);
 }
};
Grain g;
"""
stone = noise+"""
float2 q=PosWS.xy+PosWS.z*float2(.46,.73);
float patina=.48+.36*g.n(q*.022)+.21*g.n(q*.17)+.17*g.n(q*.7);
"""
slate=material('Courtyard',stone+"""
float2 uv=q/float2(160,80);
uv.x+=floor(uv.y)*.5;
float2 edge=abs(frac(uv)-.5);
float gap=min((.5-edge.x)*160,(.5-edge.y)*80);
float3 rock=float3(.175,.222,.246)*patina*(.75+.35*g.n(floor(uv)));
float r=length(q);
float angle=atan2(q.y,q.x);
float2 spoke=float2(cos(angle*8),sin(angle*32));
float ringDist=min(abs(r-518),abs(r-558));
float inlay=max(1-smoothstep(2,3,ringDist),step(.65,abs(spoke.y))*step(abs(r-538),10));
float eye=abs(length(q*float2(1.9,1)+float2(150*sign(q.x),0))-315);
inlay=max(inlay,1-smoothstep(3,5,min(eye,abs(r-73))));
return lerp(rock,float3(.56,.314,.083)*patina,inlay)*(.23+.77*smoothstep(.6,2.3,gap));
""",wp,rough=.51)
def surface(name, rgb):
    return material(name,stone+'return patina*float3'+str(rgb)+';',wp)
rock=surface('Stone',(.27,.31,.31))
ink=surface('Tile',(.044,.067,.083))
red=surface('Cinnabar',(.36,.048,.023))
gold=surface('Brass',(.72,.393,.098))
crag=surface('Cliff',(.107,.16,.184))
pine=surface('Pine',(.02,.078,.062))
sky=material('Sunset',noise+"""
float3 d=-normalize(ViewRay);
float2 az=normalize(d.xy+.0001);
float sun=saturate(dot(d,normalize(float3(1,-.4,.147))));
float3 haze=float3(1.48,.77,.39);
float3 c=lerp(haze,float3(.067,.206,.31),smoothstep(-.03,.63,d.z));
float2 cloud=d.xy/(.27+max(0.,d.z))*3;
c+=float3(.42,.24,.12)*smoothstep(.46,.74,g.n(cloud)*.7+g.n(cloud*4)*.3);
c+=float3(1,.42,.13)*(pow(sun,16)*1.7+smoothstep(.9987,.99895,sun)*6);
for(int j=0;j<4;j++){
    float2 t=az*(6.+4*j)+j*23.;
    float top=.024-.063*j+.22*g.n(t)+.067*g.n(t*4)+.017*g.n(t*17);
    float3 layer=lerp(float3(.12,.215,.267),haze,.62-.18*j);
    c=lerp(c,layer+.29*saturate((top-d.z)*5),smoothstep(-.002,.002,top-d.z));
}
return c;
""",{'ViewRay':u.MaterialExpressionCameraVectorWS},False)
fire=material('Incense',"""
float h=(PosWS.z-146)/290;
return lerp(float3(8,1.75,.15),float3(.095,.078,.08),smoothstep(.03,.29,h));
""",dict(wp,Tex=u.MaterialExpressionTextureCoordinate,ClockSec=u.MaterialExpressionTime),False,noise+"""
float h=saturate((PosWS.z-146)/290);
float x=Tex.x-.5;
float w=g.n(float2(x*4+PosWS.x*.002,h*5-ClockSec*2));
x+=h*.17+.16*(w-.5);
float f=1-smoothstep(.02,.26,abs(x)+h*.79-w*.103);
float s=(1-smoothstep(.01,.4,abs(x)))*w*.55*(1-h);
return max(f,s)*smoothstep(0,.025,h);
""")
group('Painted horizon','Sphere',sky,[tr((0,0,0),(82000,)*3)],False,False)
group('Inlaid platform','Cube',slate,[tr((0,0,-180),(3300,3300,360))],True)

def lamp(cls, component, name, pos, tint, power, yaw=0, pitch=0, shadow=False):
    light=spawn(cls,name,pos,yaw,pitch).get_component_by_class(component)
    light.set_mobility(u.ComponentMobility.MOVABLE)
    light.set_light_color(C(*tint,1))
    light.set_intensity(power)
    prop(light,cast_shadows=shadow)
    return light

lamp(u.DirectionalLight,u.DirectionalLightComponent,'Amber sun',(0,0,900),(1,.65,.38),6,152,-23,True)
lamp(u.DirectionalLight,u.DirectionalLightComponent,'Sky fill',(0,0,850),(.49,.72,1),2.5,-20,-58)
lamp(u.SkyLight,u.SkyLightComponent,'Sky bounce',(0,0,700),(.67,.82,1),.43)
fog=spawn(u.ExponentialHeightFog,'River mist',(0,0,-120)).get_component_by_class(u.ExponentialHeightFogComponent)
fog.set_fog_density(.017)
fog.set_fog_cutoff_distance(31000)
fog.set_volumetric_fog(True)
fog.set_volumetric_fog_distance(5400)
volume=spawn(u.PostProcessVolume,'Dusk',(0,0,-500))
settings=prop(volume.get_editor_property('settings'),override_auto_exposure_min_brightness=True,
              override_auto_exposure_max_brightness=True,override_auto_exposure_bias=True,
              auto_exposure_min_brightness=0,auto_exposure_max_brightness=0,auto_exposure_bias=0)
prop(volume,unbound=True,settings=settings)

# Keep decorative silhouettes outside one continuous player and camera boundary.
batches={}
def piece(name, mat, pos, size, yaw=0, pitch=0, roll=0, mesh='Cube'):
    batches.setdefault((name,mesh,mat),[]).append(tr(pos,size,yaw,pitch,roll))

walls=[]
for side in range(4):
    yaw=side*90
    def edge(x,y,z):
        return [(x,y,z),(-y,x,z),(-x,-y,z),(y,-x,z)][side]
    walls.append(tr(edge(1490,0,430),(100,3200,880),yaw))
    for z,w,h,mat in [(15,154,30,rock),(41,85,28,ink),(99,65,17,rock),(111,71,7,gold)]:
        piece('Rail',mat,edge(1530,0,z),(w,3110,h),yaw)
    for i in range(-12,12):
        y=i*128
        piece('Balusters',rock,edge(1530,y,70),(32,32,96))
        if i%3==0:
            for z,d,h,mat in [(86,67,132,rock),(138,82,15,ink),(155,58,20,rock),(169,49,8,gold)]:
                piece('Posts',mat,edge(1530,y,z),(d,d,h))
    for s in (-1,1):
        pos=edge(1510,s*810,0)
        for z,d,h,mat in [(27,138,54,ink),(76,94,50,rock),(108,75,16,gold),
                          (126,116,26,ink),(143,131,13,gold),(152,137,6,ink)]:
            piece('Brazier',mat,edge(1510,s*810,z),(d,d,h),mesh='Cylinder')
        for angle in (0,90):
            piece('Flames',fire,edge(1510,s*810,291),(178,290,1),angle,0,90,'Plane')
        torch=lamp(u.PointLight,u.PointLightComponent,'Firelight',edge(1410,s*810,187),(1,.21,.034),180)
        torch.set_attenuation_radius(537)
        # Fractured watch pillars
        h=rng.choice([262,423,628,810])
        for z,d,t,mat in [(42,207,84,rock),(104,173,38,ink),(120+h/2,133,h,rock),
                          (155,147,22,gold),(h+102,156,31,ink),(h+126,184,19,rock)]:
            piece('Watch',mat,edge(1590,s*1260,z),(d,d,t),yaw+7)
        piece('Pennant',red,edge(1506,s*1260,h*.59+89),(6,78,h*.8),yaw)
        piece('Pennant',gold,edge(1502,s*1260,h*.19+109),(8,80,9),yaw)
boundary=group('Boundary','Cube',rock,walls,True,False)
boundary.get_owner().set_actor_hidden_in_game(True)
boundary.set_visibility(False)

# Three spans with flared eaves, bracket sets and a broken right wing.
for y,h in [(-702,479),(-331,685),(331,685),(702,245)]:
    for z,d,t,mat in [(53,156,106,rock),(126,131,40,ink),(h/2+71,88,h-142,red),
                      (165,103,20,gold),(h-42,101,20,gold),(h-12,119,25,ink)]:
        piece('Gate piers',mat,(1615,y,z),(d,d,t),mesh='Cylinder')
    for k in range(3):
        piece('Brackets',red,(1615,y,h+k*28),(140+k*55,92+k*61,27))
        piece('Brackets',gold,(1615,y,h+14+k*28),(147+k*55,96+k*61,5))
for y,z,width in [(0,576,936),(-520,394,535)]:
    for offset,d,t,mat in [(0,65,42,red),(25,73,8,gold),(99,79,39,red),(135,120,31,ink)]:
        piece('Lintel',mat,(1615,y,z+offset),(d,width,t))
    for i in range(-12,13):
        bend=(i/12)**4
        for s in (-1,1):
            piece('Eaves',ink,(1615+s*84,y+i*width/24,z+205+bend*77),
                  (207,width/24+7,25),0,-s*25, -i**3*.015)
            piece('Eaves',gold,(1615+s*175,y+i*width/24,z+160+bend*77),
                  (14,width/24+9,10),0,0,-i**3*.015)
        piece('Ridge',ink,(1615,y+i*width/24,z+256+bend*77),(37,width/24+8,42))
piece('Tablet',gold,(1535,0,626),(33,227,147))
piece('Tablet',ink,(1515,0,626),(15,212,133))
for s in (-1,1):
    for k in (-1,1):
        piece('Seal',gold,(1501,s*39,626+k*21),(10,94,7),0,0,28*s*k)
piece('Seal',gold,(1500,0,626),(12,29,57),mesh='Sphere')
for i in range(9):
    piece('Fallen stones',rock,(1620,408+i*31,125),(145,94,147),i*28,17*i)

for i in range(48):
    angle=i*math.pi/24
    radius=rng.uniform(3300,8500)
    x,y=math.cos(angle)*radius,math.sin(angle)*radius
    peak=rng.uniform(300,2640) if abs(y)>1750 else 380
    for j in range(5):
        height=peak+1200-rng.uniform(0,840)
        piece('Gorge',crag,(x+rng.uniform(-511,511),y+rng.uniform(-511,511),height/2-1200),
              (rng.uniform(320,970),rng.uniform(435,890),height),i*47,rng.uniform(-13,13),rng.uniform(-9,9))
    if i%3==0 and i!=0:
        x,y=math.cos(angle)*2460,math.sin(angle)*2460
        height=rng.uniform(420,1010)
        piece('Roots',ink,(x,y,height*.42),(54,65,height*1.25),i*67,14,0,'Cylinder')
        for j in range(8):
            z=height*(.52+.065*j)
            dx=rng.uniform(-243,243)*(1-j*.08)
            piece('Pines',pine,(x+dx,y+rng.uniform(-140,140),z),(526-j*39,441-j*27,133),j*63,6,0,'Sphere')
for (label,mesh,mat),instances in batches.items():
    group(label+' '+mat.get_name(),mesh,mat,instances,False,label not in ('Flames','Gorge'))

if not level.save_current_level():
    raise RuntimeError(world)
u.log('COURT saved '+world)
