"""The front (1 unit = 100 panel units; 15 x 9.9): black lacquer, satin silver and gold, in the line of FLUEGELSCHLAG and NACHTEULE.
   python3 front.py OUT PERCENT SAMPLES panel|look [x y w h of a part]"""
import sys, os; sys.path.insert(0,os.path.dirname(os.path.abspath(__file__)))
import common as C; from common import *
out=sys.argv[1]; pct=int(sys.argv[2]); spp=int(sys.argv[3]); what=sys.argv[4]; D=os.path.join(os.path.dirname(os.path.abspath(__file__)),'fonts','')
s=C.reset(8); W,H=15.0,9.9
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


laq=mat('laq',(.0050,.0050,.0056),.09,0,.006,2.2,.03,coat=1); deckm=mat('deckm',(.015,.0148,.0155),.46,0,.30,150,.05,coat=.10); sil=brushed('sil',(.50,.495,.50),.24,.7); silt=turned('silt',(.60,.595,.60),.27,.80); silr=mat('silr',(.46,.455,.46),.42,1,.03,60,.05); silk=mat('silk',(.50,.495,.50),.20,1,.03,60,.05); gld=mat('gld',(1.,.66,.25),.12,1,rvar=.02); gldt=turned('gldt',(1.,.68,.28),.17); well=mat('well',(.004,.004,.0045),.5)
ink=mat('ink',(.80,.76,.68),.5,0,rvar=0,emit=(.85,.79,.68),es=.32); inkd=mat('inkd',(.34,.32,.29),.5,0,rvar=0,emit=(.5,.45,.38),es=.10); pearlm=mat('pearl2',(.72,.70,.65),.14,0,.10,7,.06,coat=1); nickd=mat('nickd',(.10,.10,.105),.3,1,rvar=0); glowm=mat('glowm',(.6,.26,.05),.35,0,rvar=0,emit=(1,.42,.09),es=1.9)
def knob(x,y,v,k=.40):
    """satin silver, a gold ring, a dark line"""
    q=U(x,y); e=bpy.data.objects.new('k',None); C.sc.collection.objects.link(e); e.location=(*q,0)
    kn=lambda t,h:(.013*max(0,math.cos(2*math.pi*t*56))**1.2 if .06<h<.30 else 0)
    link(lathe([(k*1.13,0),(k*1.14,.022),(k*1.10,.040),(k*1.05,.040),(k*1.04,.020)],gld,192),'g',None,par=e)
    link(lathe([(k*1.0,0),(k*1.0,.05),(k*.985,.07),(k*.955,.32),(k*.94,.345),(k*.90,.36)],silk,448,flute=kn),'b',None,par=e); link(lathe([(k*.905,.356),(k*.895,.370),(k*.875,.376),(k*.85,.377),(.002,.378)],silt,192),'t',None,par=e)
    box(0,k*.56,.379,.040,k*.56,.006,gap,.0,par=e); e.rotation_euler[2]=math.radians(135-270*v); return e
def pump(x,y,v,k):
    """the big one: a key of the saxophone, gold on silver, with its mother of pearl"""
    q=U(x,y); e=bpy.data.objects.new('p',None); C.sc.collection.objects.link(e); e.location=(*q,0)
    kn=lambda t,h:(.013*max(0,math.cos(2*math.pi*t*110))**1.2 if .06<h<.36 else 0)
    link(lathe([(k*1.0,0),(k*1.0,.05),(k*.99,.07),(k*.975,.38),(k*.965,.41),(k*.94,.43),(k*.90,.435)],silk,880,flute=kn),'b',None,par=e); link(lathe([(k*.905,.430),(k*.80,.432),(k*.775,.425)],silt,256),'s',None,par=e)
    link(lathe([(k*.775,.41),(k*.775,.47),(k*.762,.498),(k*.73,.512),(k*.60,.528),(k*.40,.545),(k*.27,.552)],gldt,256),'c',None,par=e); link(lathe([(k*.28,.54),(k*.28,.585),(k*.262,.600),(k*.240,.594),(k*.236,.575)],gld,128),'c',None,par=e); link(lathe([(k*.236,.57),(k*.225,.594),(k*.14,.606),(.002,.610)],pearlm,96),'pl',None,par=e)
    box(0,k*.855,.436,.040,k*.125,.014,gap,.005,par=e); e.rotation_euler[2]=math.radians(135-270*v); return e
YK=836; LEFT=[('BOTTOM',112),('MOUTH',246),('AIR',380),('GROWL',514)]; RIGHT=[('SCOOP',986),('VIBRATO',1120),('ROOM',1254),('VOLUME',1388)]; PX,PY,PR=750,826,.80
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
    slab(prect(-20,702,1540,320,.05),[],.0,.012,deckm,.004); 
    for o in C.sc.objects:
        if o.name.startswith('slab') and o.data.materials[0]==deckm: o.location.z=.312
def lift(f,z=.318):
    n=set(C.sc.objects); f(); [setattr(o,'location',(o.location.x,o.location.y,o.location.z+z)) for o in C.sc.objects if o not in n and not o.parent]
def words():
    plate(216,3.60); plate(1284,3.60); text('Heisse Luft',750,664,.10,.60,'Yellowtail-Regular',gld,ext=.022,bev=.011)
    for t,x0,x1 in (('TONE',LEFT[0][1],LEFT[1][1]),('BREATH',LEFT[2][1],LEFT[3][1]),('PLAYER',RIGHT[0][1],RIGHT[1][1]),('STAGE',RIGHT[2][1],RIGHT[3][1])):
        m=(x0+x1)/2; w=len(t)*6+16; text(t,m,738,.006,.175,'Barlow-SemiBold',ink,sp=1.35)
        for a,b in ((x0-46,m-w),(m+w,x1+46)): p=U(a,738); r=U(b,738); box((p[0]+r[0])/2,p[1],.003,r[0]-p[0],.012,.004,inkd,0)
    for n,x in LEFT+RIGHT: ticks(x,YK,.555,11); text(n,x,YK+84,.006,.185,'Barlow-Bold',ink,sp=1.05)
    q=U(PX,PY); link(lathe([(1.06,0),(1.065,.03),(1.045,.052),(1.01,.052),(.995,.03)],silr,256),'seat',None,(*q,0)); link(lathe([(1.0,.028),(.99,.040),(.978,.028)],gld,256),'seat2',None,(*q,0)); link(lathe([(.990,.030),(.985,.036),(.002,.036)],well,160),'w',None,(*q,0))
    for k in range(41):      # the breath: forty small lights round the big key
        a=math.radians(225-270*k/40); link(lathe([(.020,.0),(.021,.018),(.013,.028),(.002,.031)],glowm if k<=26 else nickd,20),'led',None,(q[0]+.893*math.cos(a),q[1]+.893*math.sin(a),.034))
    text('PUMPE',PX,955,.006,.205,'Barlow-Bold',ink,sp=1.30)
def lights():
    world((.050,.050,.052),.5)
    area((-6,7.5,8),(-1,0,0),8,1.4,640,(1,.96,.91)); area((-10,-3,5),(-2,-3,0),1.4,5,130,(.86,.93,1)); area((0,-10,6),(0,-3,0),14,1.2,170,(1,.93,.84)); area((-2.5,-.4,13),(-1,-3,0),11,1.1,150,(1,.95,.88)); o=area((0,-3,15),(0,-3,0),16,8,200,(1,.97,.93)); o.visible_glossy=False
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
    only(('pearl2',),(area((-2,3,12),(0,-3,0),4,2,60,(1,1,1)),))
C.sc.view_settings.exposure=.40
def camera(x,y,w,h,ppu):
    c=bpy.data.cameras.new('c'); c.type='ORTHO'; c.ortho_scale=max(w,h); o=bpy.data.objects.new('c',c); C.sc.collection.objects.link(o); C.sc.camera=o; o.location=(x,y,20); r=C.sc.render; r.resolution_x=round(w*ppu); r.resolution_y=round(h*ppu); r.resolution_percentage=pct
panel(); lift(words); camera(0,0,W,H,100)
if what=='look':
    random.seed(3)
    for (n,x),v in zip(LEFT+RIGHT,(.62,.45,.40,.55,.38,.52,.42,.70)): e=knob(x,YK,v); e.location.z=.32
    e=pump(PX,PY,.65,PR); e.location.z=.32
box(0,0,-1,40,40,.1,gap,0); lights(); r=C.sc.render
if len(sys.argv)>5: x,y,w,h=map(float,sys.argv[5:9]); r.use_border=True; r.use_crop_to_border=True; r.border_min_x=x/1500; r.border_max_x=(x+w)/1500; r.border_min_y=1-(y+h)/990; r.border_max_y=1-y/990
go(f'{out}/{what}.png',spp)
