"""Ajoute la serigraphie des composants (couche 3, face composants) au circuit EasyEDA, sans toucher au cuivre.
usage : python serig_easyeda.py entree.json sortie.json [apercu.png]"""
import json,re,sys,math
from matplotlib.textpath import TextPath
from matplotlib.font_manager import FontProperties
X=lambda v:round(4000+v/.254,3); Y=lambda v:round(3000+v/.254,3)
FP=FontProperties(family='DejaVu Sans'); CAP=TextPath((0,0),'H',size=10,prop=FP).get_extents().height
n=[0]
def gid(): n[0]+=1; return f'gsk{n[0]}'
src=json.load(open(sys.argv[1],encoding='utf-8'))
L={c['ref']:c for c in json.load(open(__file__.replace('serig_easyeda.py','layout.json'),encoding='utf-8'))['comps']}
lines={}; texts={}
def line(r,*p): lines.setdefault(r,[]).append(p)
def rect(r,x0,y0,x1,y1): line(r,(x0,y0),(x1,y0),(x1,y1),(x0,y1),(x0,y0))
def circ(r,x,y,rad): line(r,*[(x+rad*math.cos(i*math.pi/24),y+rad*math.sin(i*math.pi/24)) for i in range(49)])
def text(r,s,x,y,h=1.0,a='m',rot=0,kind='L'): texts.setdefault(r,[]).append((s,x,y,h,a,rot,kind))
def P(r,num): return next(q for q in L[r]['pads'] if q['n']==str(num))
# ESP32 : contour de la carte, antenne, USB
x0,y0,x1,y1=L['U1']['box']; rect('U1',x0,y0,x1,y1)
rect('U1',56.7,y0+.5,74.7,13.0); text('U1','ANTENNE',65.7,10.0,1.0)
rect('U1',61.2,52.6,70.2,y1); text('U1','USB',65.7,55.6,1.4)
text('U1','U1',65.7,38.0,1.8,kind='P'); text('U1','ESP32 30 broches',65.7,41.2,1.1)
lab={14:'GND',15:'VIN',16:'3V3',17:'GND',4:'34',5:'35',6:'32',7:'33',8:'25',9:'26',10:'27',11:'14',13:'13',26:'21',29:'22'}
for k,v in lab.items():
    q=P('U1',k); text('U1',v,q['x']+(1.6 if k<=15 else -1.6),q['y'],.8,'l' if k<=15 else 'r')
# A4988
x0,y0,x1,y1=L['U2']['box']; rect('U2',x0,y0,x1,y1)
text('U2','U2',33.35,26.0,1.6,kind='P'); text('U2','A4988',33.35,29.0,1.05)
for k,v in zip(range(1,17),['EN','MS1','MS2','MS3','RST','SLP','STEP','DIR','GND','VDD','1B','1A','2A','2B','GND','VMOT']):
    q=P('U2',k); text('U2',v,q['x']+(-1.6 if k<=8 else 1.6),q['y'],.75,'r' if k<=8 else 'l')
# MP1584
x0,y0,x1,y1=L['U3']['box']; rect('U3',x0,y0,x1,y1)
text('U3','U3',38,47.2,1.6,kind='P'); text('U3','MP1584',38,50.0,1.2); text('U3','regler 5.0V',38,52.4,1.0)
text('U3','IN-',31.6,44.15,1.0); text('U3','IN+',31.6,54.8,1.0); text('U3','OUT-',44.0,44.15,1.0); text('U3','OUT+',44.0,54.8,1.0)
# bornier 12 V
x0,y0,x1,y1=L['P1']['box']; rect('P1',x0,y0,x1,y1); text('P1','P1',4.3,45.0,1.0,rot=90,kind='P')
text('P1','-',9.6,42.5,1.6); text('P1','+',9.6,47.6,1.6)
# diode : bague cote cathode (broche 2)
x0,y0,x1,y1=L['D1']['box']; y=55.2; rect('D1',x0,y0,x1,y1); line('D1',(x1-1.3,y0),(x1-1.3,y1)); line('D1',(x1-1.7,y0),(x1-1.7,y1))
text('D1','D1',16.6,54.0,1.2,kind='P'); text('D1','1N5822',16.6,56.4,.9)
# condensateur chimique
cx,cy,r=L['C1']['circ']; circ('C1',cx,cy,r)
text('C1','C1',17.6,39.25,1.2,kind='P'); text('C1','100uF',22.3,39.25,.7); text('C1','+',20,42.6,1.0)
# connecteurs
for ref,title,tx,ty,rot,names,side in [('J1','J1',13.0,35.9,0,['2B','2A','1A','1B'],'l'),('J2','J2 JOYSTICK',41.1,6.1,0,['SW','Y','X','3V3','GND'],'b'),
    ('J3','J3',87,12.4,0,['GND','VCC','SCL','SDA'],'l'),('J5','J5',87,41.6,0,['GND','DQ','3V3'],'l')]:
    x0,y0,x1,y1=L[ref]['box']; rect(ref,x0,y0,x1,y1); text(ref,title,tx,ty,1.1,kind='P')
    for q,v in zip(L[ref]['pads'],names):
        if side=='l': text(ref,v,x0-.4,q['y'],.8,'r')
        else: text(ref,v,q['x'],11.6,.75)
text('J1','MOTEUR',10,22.6,1.1); text('J3','OLED',87,26.6,1.1); text('J5','TEMP',87,53.2,1.1)
# resistances et strap
x0,y0,x1,y1=L['R1']['box']; rect('R1',x0,y0,x1,y1); line('R1',(73.8,56.5),(x0,56.5)); line('R1',(x1,56.5),(81.4,56.5)); text('R1','R1 4k7',(x0+x1)/2,56.5,1.0,kind='P')
x0,y0,x1,y1=L['R2']['box']; rect('R2',x0,y0,x1,y1); line('R2',(33,5.2),(33,y0)); line('R2',(33,y1),(33,12.6)); text('R2','R2 10k',33,8.9,.9,rot=90,kind='P')
line('ST1',(50,4.0),(50,7.6)); text('ST1','STRAP',48.7,5.8,.9,rot=90,kind='P')

def glyphs(s,x,y,h,a,rot):
    tp=TextPath((0,0),s,size=10,prop=FP); f=h/CAP; b=tp.get_extents()
    ref={'m':(b.x0+b.x1)/2,'l':b.x0,'r':b.x1}[a]; cy=CAP/2 if s not in '-+' else (b.y0+b.y1)/2
    out=[]
    for p in tp.to_polygons():
        q=[]
        for px,py in p:
            u,v=(px-ref)*f,-(py-cy)*f
            if rot: u,v=v,-u
            q.append((x+u,y+v))
        out.append(q)
    return out
def find(c):
    pads=[s.split('~') for s in c.split('#@$')[1:] if s.startswith('PAD')]
    pts=[((float(f[2])-4000)*.254,(float(f[3])-3000)*.254) for f in pads]
    for r,d in L.items():
        if len(d['pads'])==len(pts) and all(min(math.hypot(q['x']-x,q['y']-y) for x,y in pts)<.05 for q in d['pads']): return r
    raise SystemExit('composant non reconnu : '+c[:120])
done=[]
for i,s in enumerate(src['shape']):
    if not s.startswith('LIB'): continue
    r=find(s); done.append(r)
    if '~gsk' in s: raise SystemExit('serigraphie deja presente')
    add=[f"TRACK~0.6~3~~{' '.join(f'{X(a)} {Y(b)}' for a,b in p)}~{gid()}~0" for p in lines.get(r,[])]
    for t,x,y,h,a,rot,kind in texts.get(r,[]):
        g=glyphs(t,x,y,h,a,rot); d=' '.join('M '+' L '.join(f'{X(u)} {Y(v)}' for u,v in p) for p in g)
        us=[u for p in g for u,v in p]; vs=[v for p in g for u,v in p]
        add.append(f"TEXT~{kind}~{X(min(us))}~{Y(max(vs))}~0.5~{rot}~0~3~~{h/.254:.2f}~{t}~{d}~~{gid()}~~0~")
    src['shape'][i]=s+''.join('#@$'+a for a in add)
assert sorted(done)==sorted(L), (done,list(L))
json.dump(src,open(sys.argv[2],'w',encoding='utf-8'),ensure_ascii=False,separators=(',',':'))
print(len(done),'composants,',sum(map(len,lines.values())),'traits,',sum(map(len,texts.values())),'textes')
if len(sys.argv)>3:
    import matplotlib; matplotlib.use('Agg')
    import matplotlib.pyplot as plt
    from shapely.geometry import box,LineString,Polygon
    from shapely.ops import unary_union
    fig,ax=plt.subplots(figsize=(18.8,12),dpi=100); ax.set_facecolor('#1d4d2b')
    pads=[]
    for c in L.values():
        for q in c['pads']:
            d=q['d']/2; pads.append((c['ref'],q['n'],box(q['x']-d,q['y']-d,q['x']+d,q['y']+d)))
            ax.add_patch(plt.Rectangle((q['x']-d,q['y']-d),2*d,2*d,color='#c9a14a'))
    for pl in lines.values():
        for p in pl: ax.plot(*zip(*p),color='#ffe14d',lw=1)
    boxes=[]
    for r,tl in texts.items():
        for t,x,y,h,a,rot,kind in tl:
            g=glyphs(t,x,y,h,a,rot); pts=[q for p in g for q in p]
            b=box(min(u for u,v in pts),min(v for u,v in pts),max(u for u,v in pts),max(v for u,v in pts)); boxes.append((r,t,b))
            for p in g: ax.plot(*zip(*p),color='white',lw=.7)
    for i,(r,t,b) in enumerate(boxes):
        for pr,pn,p in pads:
            if b.intersection(p).area>.01: print('texte sur pastille',r,t,pr,pn)
        for r2,t2,b2 in boxes[i+1:]:
            if b.intersection(b2).area>.05: print('textes superposes',r,t,'/',r2,t2)
        for lr,pl in lines.items():
            for p in pl:
                if LineString(p).intersects(b.buffer(-.1)): print('trait sur texte',lr,'->',r,t)
    ax.set_xlim(0,94); ax.set_ylim(60,0); ax.set_aspect('equal'); ax.set_xticks([]); ax.set_yticks([]); plt.tight_layout(); plt.savefig(sys.argv[3])
