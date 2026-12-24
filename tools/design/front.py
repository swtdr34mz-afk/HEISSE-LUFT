"""The front (1 unit = 100 panel units; 15 x 10.24): black lacquer, satin silver and gold, in the line of FLUEGELSCHLAG and NACHTEULE.
   python3 front.py OUT PERCENT SAMPLES panel|look|lit [x y w h of a part]; panel: the knobs without their lines, the lights off; lit: the same, the lights on"""
import sys, os; sys.path.insert(0,os.path.dirname(os.path.abspath(__file__)))
import common as C; from common import *
out=sys.argv[1]; pct=int(sys.argv[2]); spp=int(sys.argv[3]); what=sys.argv[4]; D=os.path.join(os.path.dirname(os.path.abspath(__file__)),'fonts','')
s=C.reset(8); W,H=15.0,10.24
U=lambda x,y:(x/100-W/2,H/2-y/100)          # panel units -> scene
maple=wood('maple',(.095,.012,.004),(.27,.050,.012),.18,1,1,.8); lac=mat('lac',(.010,.010,.012),.10,0,.01,3,.04,coat=1)
gren=wood('gren',(.0065,.0048,.0042),(.042,.025,.017),.32,.35,0,.75); grenk=wood('grenk',(.008,.006,.005),(.036,.022,.015),.24,.6,2,1.6)
def brushed(name,col,rough,an=.75,axis='X'):
    m=mat(name,col,rough,1,.05,60,.05,stretch=(1,46,1),aniso=an); nt=m.node_tree; b=nt.nodes['Principled BSDF']; t=nt.nodes.new('ShaderNodeTangent'); t.direction_type='RADIAL'; t.axis='Y' if axis=='X' else 'X'; nt.links.new(t.outputs[0],b.inputs['Tangent']); return m
alu=brushed('alu',(.62,.62,.64),.26); chrome=mat('chrome',(.86,.85,.84),.15,1,rvar=.02); black=mat('black',(.17,.165,.16),.30,1,rvar=.04); gap=mat('gap',(.002,.002,.003),.8)
silver=mat('silver',(.80,.78,.73),.5,.2,rvar=0,emit=(.80,.77,.70),es=.16); dim=mat('dim',(.42,.41,.39),.5,.5,rvar=0); blk=mat('blk',(.026,.025,.025),.30,0,.05,120,.06,coat=.35)
face=turned('face',(.70,.69,.68),.25); edge=turned('edge',(.86,.86,.87),.06,0); rub=mat('rub',(.010,.010,.011),.55,0,.2,120)
fonts={}
def text(t,x,y,z,size,font,m,al='CENTER',sp=1.0,ext=0,bev=0,shear=0):
    f=fonts.setdefault(font,bpy.data.fonts.load(D+font+'.ttf')); c=bpy.data.curves.new('t','FONT'); c.body=t; c.font=f; c.size=size; c.align_x=al; c.align_y='CENTER'; c.space_character=sp; c.extrude=ext; c.bevel_depth=bev; c.bevel_resolution=4; c.shear=shear
    o=bpy.data.objects.new('t',c); C.sc.collection.objects.link(o); q=U(x,y); o.location=(*q,z); c.materials.append(m); return o
def rr(x,y,w,h,r,n=10):
    ps=[]
    for cx,cy,a in ((x+w/2-r,y+h/2-r,0),(x-w/2+r,y+h/2-r,90),(x-w/2+r,y-h/2+r,180),(x+w/2-r,y-h/2+r,270)):
        for i in range(n+1): t=math.radians(a+90*i/n); ps.append((cx+r*math.cos(t),cy+r*math.sin(t)))
    return ps
def slab(outer,holes,z0,z1,m,r=.03):
    cu=bpy.data.curves.new('s','CURVE'); cu.dimensions='2D'; cu.fill_mode='BOTH'
    for ps in [outer]+holes:
        sp=cu.splines.new('POLY'); sp.points.add(len(ps)-1); sp.use_cyclic_u=True
        for p,q in zip(sp.points,ps): p.co=(q[0],q[1],0,1)
    cu.extrude=(z1-z0)/2-r; cu.bevel_depth=r; cu.bevel_resolution=4; cu.offset=-r
    o=bpy.data.objects.new('slab',cu); C.sc.collection.objects.link(o); o.location.z=(z0+z1)/2; cu.materials.append(m); return o
def prect(x,y,w,h,r): q=U(x+w/2,y+h/2); return rr(*q,w/100,h/100,r)
def screw(x,y,z,m=black):
    q=U(x,y); link(lathe([(.082,0),(.082,.02),(.066,.036)],m,40),'s',None,(*q,z)); 
    a=random.uniform(0,3)
    for k in (0,1): box(q[0],q[1],z+.034,.085,.018,.008,gap,0,(0,0,a+k*math.pi/2))
gold=mat('gold',(.95,.68,.32),.13,1,rvar=.03); pearlm=mat('pearlm',(.86,.86,.83),.16,0,rvar=.05,coat=1)
velvet=mat('velvet',(.006,.040,.038),.95,0,.35,260,sheen=.5,rvar=.03); velvet.node_tree.nodes['Principled BSDF'].inputs['Sheen Tint'].default_value=(.05,.42,.40,1)


laq=mat('laq',(.0050,.0050,.0056),.09,0,.0022,2.2,.03,coat=1); deckm=mat('deckm',(.015,.0148,.0155),.46,0,.30,150,.05,coat=.10); sil=brushed('sil',(.50,.495,.50),.24,.7); silt=turned('silt',(.60,.595,.60),.27,.80); silr=mat('silr',(.46,.455,.46),.42,1,.03,60,.05); silk=mat('silk',(.50,.495,.50),.20,1,.03,60,.05); gld=mat('gld',(1.,.66,.25),.12,1,rvar=.02); gldt=turned('gldt',(1.,.68,.28),.17); well=mat('well',(.004,.004,.0045),.5)
ink=mat('ink',(.86,.82,.74),.5,0,rvar=0,emit=(.92,.86,.74),es=.50); inkd=mat('inkd',(.62,.46,.26),.5,0,rvar=0,emit=(.85,.60,.30),es=.26); pearlm=mat('pearl2',(.72,.70,.65),.14,0,.10,7,.06,coat=1); nickd=mat('nickd',(.10,.10,.105),.3,1,rvar=0); glowm=mat('glowm',(.6,.26,.05),.35,0,rvar=0,emit=(1,.42,.09),es=1.9)
def knob(x,y,v,k=.40):
    """satin silver, a gold ring, a dark line"""
    q=U(x,y); e=bpy.data.objects.new('k',None); C.sc.collection.objects.link(e); e.location=(*q,0)
    kn=lambda t,h:(.013*max(0,math.cos(2*math.pi*t*56))**1.2 if .06<h<.30 else 0)
    link(lathe([(k*1.13,0),(k*1.14,.022),(k*1.10,.040),(k*1.05,.040),(k*1.04,.020)],gld,192),'g',None,par=e)
    link(lathe([(k*1.0,0),(k*1.0,.05),(k*.985,.07),(k*.955,.32),(k*.94,.345),(k*.90,.36)],silk,448,flute=kn),'b',None,par=e); link(lathe([(k*.905,.356),(k*.895,.370),(k*.875,.376),(k*.85,.377),(.002,.378)],silt,192),'t',None,par=e)
    if what=='look': box(0,k*.56,.379,.040,k*.56,.006,gap,.0,par=e)
    e.rotation_euler[2]=math.radians(135-270*v); return e
def pump(x,y,v,k):
    """the big one: a key of the saxophone, gold on silver, with its mother of pearl"""
    q=U(x,y); e=bpy.data.objects.new('p',None); C.sc.collection.objects.link(e); e.location=(*q,0)
    kn=lambda t,h:(.013*max(0,math.cos(2*math.pi*t*110))**1.2 if .06<h<.36 else 0)
    link(lathe([(k*1.0,0),(k*1.0,.05),(k*.99,.07),(k*.975,.38),(k*.965,.41),(k*.94,.43),(k*.90,.435)],silk,880,flute=kn),'b',None,par=e); link(lathe([(k*.905,.430),(k*.80,.432),(k*.775,.425)],silt,256),'s',None,par=e)
    link(lathe([(k*.775,.41),(k*.775,.47),(k*.762,.498),(k*.73,.512),(k*.60,.528),(k*.40,.545),(k*.27,.552)],gldt,256),'c',None,par=e); link(lathe([(k*.28,.54),(k*.28,.585),(k*.262,.600),(k*.240,.594),(k*.236,.575)],gld,128),'c',None,par=e); link(lathe([(k*.236,.57),(k*.225,.594),(k*.14,.606),(.002,.610)],pearlm,96),'pl',None,par=e)
    if what=='look': box(0,k*.855,.436,.040,k*.125,.014,gap,.005,par=e)
    e.rotation_euler[2]=math.radians(135-270*v); return e
YK=844; LEFT=[('BOTTOM',126),('MOUTH',256),('AIR',386),('GROWL',516)]; RIGHT=[('SCOOP',984),('VIBRATO',1114),('ROOM',1244),('VOLUME',1374)]; PX,PY,PR=750,828,.63
Z0=.312; ZS=lambda y: Z0+.20*(1-((y-845)/139)**2)      # the deck is bowed like the tube of the instrument
def ticks(x,y,r,n,l=.05):
    for k in range(n):
        a=math.radians(225-270*k/(n-1)); q=U(x,y); big=k in (0,n//2,n-1); L=l if big else l*.6; box(q[0]+(r+L/2)*math.cos(a),q[1]+(r+L/2)*math.sin(a),.004,L,.013,.004,ink if big else inkd,0,(0,0,a))
def plate(x,w,h=.46):
    q=U(x,666); slab(rr(*q,w,h,.08),[rr(*q,w-.13,h-.13,.045)],.0,.085,sil,.024); slab(rr(*q,w-.10,h-.10,.05),[rr(*q,w-.15,h-.15,.04)],.0,.070,gld,.008); box(q[0],q[1],.004,w-.12,h-.12,.01,well,0)
def panel():
    slab(rr(0,0,W+.3,H+.3,.12),[prect(50,44,1400,576,.12)],-.4,.30,laq,.05)
    slab(prect(38,32,1424,600,.20),[prect(47,41,1406,582,.14)],.16,.38,sil,.040); slab(prect(46.5,40.5,1407,583,.145),[prect(50.5,44.5,1399,575,.115)],.14,.335,gld,.018)
    a=U(0,634); 
    for y in (637,699): q=U(750,y); box(q[0],q[1],.300,W+.4,.030,.03,gap,.004); box(q[0],q[1]-.022,.300,W+.4,.010,.016,sil,.003)
    # the deck lies in a frame like the window's
    slab(prect(38,704,1424,288,.18),[prect(47,713,1406,270,.12)],.16,.40,sil,.040); slab(prect(46.5,712.5,1407,271,.125),[prect(50.5,716.5,1399,263,.10)],.14,.365,gld,.018)
    me=bpy.data.meshes.new('deck'); n=60; V=[]; 
    for i in range(n+1): y=979-268*i/n; V+=[(*U(47,y),ZS(y)),(*U(1453,y),ZS(y))]
    me.from_pydata(V,[],[(2*i,2*i+1,2*i+3,2*i+2) for i in range(n)]); uv=me.uv_layers.new()
    for l in me.loops: uv.data[l.index].uv=((5+1406*(l.vertex_index%2))/1416,(5+268*(l.vertex_index//2)/n)/278)
    for p in me.polygons: p.use_smooth=True
    link(me,'deck',nickel())
    for x,y in ((66,732),(1434,732),(66,964),(1434,964)):       # slotted screws of gold, let into the plate
        q=U(x,y); link(lathe([(.098,-.02),(.098,.006),(.090,.014),(.083,.004)],sil,64),'cs',None,(*q,ZS(y)-.004)); e=bpy.data.objects.new('sc',None); C.sc.collection.objects.link(e); e.location=(*q,ZS(y)-.004); link(lathe([(.080,-.01),(.080,.012),(.070,.026),(.040,.034),(.002,.036)],gldt,64),'sc',None,par=e); box(0,0,.034,.150,.020,.020,gap,.003,par=e); e.rotation_euler[2]=random.uniform(0,3.1)
def nickel():
    m=bpy.data.materials.new('nickel'); m.use_nodes=True; nt=m.node_tree; L=nt.links.new; b=nt.nodes['Principled BSDF']
    def tex(n):
        i=bpy.data.images.load(os.path.abspath(out+'/'+n)); i.colorspace_settings.name='Non-Color'; t=nt.nodes.new('ShaderNodeTexImage'); t.image=i; t.interpolation='Cubic'; return t.outputs[0]
    def mix(fac,a,b_,dt='RGBA'):
        x=nt.nodes.new('ShaderNodeMix'); x.data_type=dt; L(fac,x.inputs[0]); ii=[i for i in x.inputs if i.type==('RGBA' if dt=='RGBA' else 'VALUE') and i.enabled][-2:]
        for i,v in zip(ii,(a,b_)): (L(v,i) if hasattr(v,'links') else setattr(i,'default_value',v))
        return [o for o in x.outputs if o.enabled][0]
    cut,mask,wear,dust=[tex(n+'.png') for n in ('cut','mask','wear','dust')]
    tc=nt.nodes.new('ShaderNodeNewGeometry'); mp=nt.nodes.new('ShaderNodeMapping'); mp.inputs['Scale'].default_value=(.35,60,1); L(tc.outputs['Position'],mp.inputs['Vector']); ns=nt.nodes.new('ShaderNodeTexNoise'); ns.inputs['Scale'].default_value=2.6; ns.inputs['Detail'].default_value=9; L(mp.outputs[0],ns.inputs['Vector']); turn=ns.outputs['Fac']      # brushed along the tube
    base=mix(turn,(.066,.065,.0672,1),(.128,.126,.1285,1)); L(mix(dust,mix(mask,base,(1.,.60,.20,1)),(.24,.22,.20,1)),b.inputs['Base Color'])
    b.inputs['Metallic'].default_value=1; b.inputs['Anisotropic'].default_value=.55; L(mix(dust,mix(mask,wear,.20,'FLOAT'),.9,'FLOAT'),b.inputs['Roughness'])
    b1=nt.nodes.new('ShaderNodeBump'); b1.inputs['Strength'].default_value=1; b1.inputs['Distance'].default_value=.0016; L(turn,b1.inputs['Height']); b2=nt.nodes.new('ShaderNodeBump'); b2.invert=True; b2.inputs['Strength'].default_value=1; b2.inputs['Distance'].default_value=.0075; L(cut,b2.inputs['Height']); L(b1.outputs[0],b2.inputs['Normal']); L(b2.outputs[0],b.inputs['Normal']); return m
def lift(f):
    n=set(C.sc.objects); f()
    for o in C.sc.objects:
        if o not in n and not o.parent: y=PY if 'flat' in o else (H/2-o.location.y)*100; o.location.z+=(ZS(y)+.004) if y>704 else .318
def words():
    plate(216,3.60); plate(1284,3.60); plate(523,1.92); plate(977,1.92); text('Heisse Luft',750,664,.10,.60,'Yellowtail-Regular',gld,ext=.022,bev=.011)
    for t,x0,x1 in (('TONE',LEFT[0][1],LEFT[1][1]),('BREATH',LEFT[2][1],LEFT[3][1]),('PLAYER',RIGHT[0][1],RIGHT[1][1]),('STAGE',RIGHT[2][1],RIGHT[3][1])):
        m=(x0+x1)/2; w=len(t)*6+16; text(t,m,744,.006,.175,'Barlow-SemiBold',ink,sp=1.35)
        for a,b in ((x0-46,m-w),(m+w,x1+46)): p=U(a,744); r=U(b,744); box((p[0]+r[0])/2,p[1],.003,r[0]-p[0],.014,.012,inkd,0)
    for n,x in LEFT+RIGHT: ticks(x,YK,.555,11); text(n,x,YK+83,.006,.185,'Barlow-Bold',ink,sp=1.05)
    q=U(PX,PY); link(lathe([(1.06,-.06),(1.06,.050),(1.045,.066),(1.015,.066),(1.005,.050),(1.004,.030)],gld,256),'seat',None,(*q,0))
    bm=bmesh.new(); R=[]; nr,na=26,1440      # the engine turned ring, sixty waves, each row a little further round
    for j in range(nr+1):
        t=j/nr; rr_=.80+.205*t; R.append([bm.verts.new((rr_*math.cos(2*math.pi*i/na),rr_*math.sin(2*math.pi*i/na),.050+.0085*abs(math.sin(48*2*math.pi*i/na+3.4*t+.9*math.sin(math.pi*2*t))))) for i in range(na)])
    for u,v in zip(R,R[1:]):
        for i in range(na): bm.faces.new((u[i],v[i],v[(i+1)%na],u[(i+1)%na]))
    me=bpy.data.meshes.new('turned'); bm.to_mesh(me); bm.free(); link(me,'turned',silk,(*q,0))
    link(lathe([(.822,.03),(.822,.066),(.812,.078),(.796,.078),(.788,.064),(.786,.040)],gld,256),'seat2',None,(*q,0)); link(lathe([(.790,.060),(.786,.066),(.002,.066)],well,160),'w',None,(*q,0))
    for k in range(41):      # the breath: forty small lights round the big key
        a=math.radians(225-270*k/40); o_=link(lathe([(.0175,.0),(.0175,.016),(.011,.025),(.002,.027)],glowm if what=='lit' or (what=='look' and k<=26) else nickd,20),'led',None,(q[0]+.710*math.cos(a),q[1]+.710*math.sin(a),.064)); o_['flat']=1
    text('PUMPE',PX,957,.006,.205,'Barlow-Bold',ink,sp=1.30)
def lights():
    world((.050,.050,.052),.5)
    area((-6,7.5,8),(-1,0,0),8,1.4,640,(1,.96,.91)); area((0,-10,6),(0,-3,0),14,1.2,170,(1,.93,.84)); o=area((0,-3,15),(0,-3,0),16,8,200,(1,.97,.93)); o.visible_glossy=False
    base=[o for o in bpy.data.objects if o.type=='LIGHT']
    def only(names,ls):
        c=bpy.data.collections.new('x')
        for o in C.sc.objects:
            if getattr(o.data,'materials',None) and any(m and m.name.split('.')[0] in names for m in o.data.materials): c.objects.link(o)
        for l in ls: l.light_linking.receiver_collection=c
    # metal sees its own soft boxes, the lacquer stays black
    only(('silt','silk','silr'),(area((-4,5,14),(0,-3,0),14,2.6,150,(1,.97,.93)),area((3,-9,12),(1,-3,0),16,2,95,(.92,.96,1)),area((0,-3,17),(0,-3,0),18,7,70,(1,.98,.95))))
    only(('gld','gldt'),(area((-3,4,14),(0,-2,0),15,2.4,230,(1,.96,.90)),area((2,-8,12),(0,-3,0),16,2,120,(1,.90,.78)),area((0,-2,17),(0,-2,0),18,8,62,(1,.92,.80))))
    only(('sil',),(area((-2,6,13),(0,0,0),16,2,170,(1,.98,.95)),area((0,-7,13),(0,0,0),16,3,170,(1,.98,.95))))
    only(('nickel',),(area((-3,7.5,11),(-1,-3.3,0),14,2.0,560,(1,.97,.93)),area((-2.5,-2.6,15),(-2,-3.3,0),9,.8,150,(1,.98,.95)),area((5,-3.2,14),(4.5,-3.4,0),4,.6,48,(1,.95,.88)),area((0,-15,9),(0,-3.5,0),15,1.4,240,(1,.86,.70)),area((-13,-3,7),(-6,-3.4,0),1.6,3,120,(1,.95,.9))))
    only(('pearl2',),(area((-2,3,12),(0,-3,0),4,2,60,(1,1,1)),))
C.sc.view_settings.exposure=.40
def camera(x,y,w,h,ppu):
    c=bpy.data.cameras.new('c'); c.type='ORTHO'; c.ortho_scale=max(w,h); o=bpy.data.objects.new('c',c); C.sc.collection.objects.link(o); C.sc.camera=o; o.location=(x,y,20); r=C.sc.render; r.resolution_x=round(w*ppu); r.resolution_y=round(h*ppu); r.resolution_percentage=pct
panel(); lift(words); camera(0,0,W,H,100)
if True:
    random.seed(3)
    for (n,x),v in zip(LEFT+RIGHT,(.62,.45,.40,.55,.38,.52,.42,.70)): e=knob(x,YK,v); e.location.z=ZS(YK)-.005
    e=pump(PX,PY,.65,PR); e.location.z=ZS(PY)+.06
box(0,0,-1,40,40,.1,gap,0); lights(); r=C.sc.render
if len(sys.argv)>5: x,y,w,h=map(float,sys.argv[5:9]); r.use_border=True; r.use_crop_to_border=True; r.border_min_x=x/1500; r.border_max_x=(x+w)/1500; r.border_min_y=1-(y+h)/1024; r.border_max_y=1-y/1024
go(f'{out}/{what}.png',spp)
