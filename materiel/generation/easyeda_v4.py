import json,os,re
from matplotlib.textpath import TextPath
from matplotlib.font_manager import FontProperties
HERE=os.path.dirname(os.path.abspath(__file__)); L=json.load(open(HERE+'/layout.json'))
U=1/.254; OX,OY=4000,3000
X=lambda v:round(OX+v*U,4); Y=lambda v:round(OY+v*U,4); S=lambda v:round(v*U,4)
k=[1000]
def gid(): k[0]+=1; return f'ggf{k[0]}'
def txt(kind,x,y,h,s):
    tp=TextPath((0,0),s,size=10,prop=FontProperties(family='DejaVu Sans')); f=h*U/7.3
    b=tp.get_extents(); cx=(b.x0+b.x1)/2; cy=(b.y0+b.y1)/2
    d=' '.join('M '+' L '.join(f'{X(x)+(px-cx)*f:.3f} {Y(y)-(py-cy)*f:.3f}' for px,py in p) for p in tp.to_polygons())
    return f'TEXT~{kind}~{X(x)}~{Y(y)}~0.4~0~0~3~~{S(h):.2f}~{s}~{d}~~{gid()}~~0~'
pk={'U1':'ESP32-DEVKIT-30PINS','U2':'A4988-CARRIER','U3':'DC-DC-STEP-DOWN-MP1584','P1':'CONN-TH_2P-P5.08','D1':'DO-27-P12.7','C1':'CAP-TH_BD8.0-P3.50','R1':'R-AXIAL-P10.16','R2':'R-AXIAL-P10.16','ST1':'STRAP-P6.4'}
lid={}
# ---------- PCB
sh=[f"TRACK~1~10~~{X(0)} {Y(0)} {X(L['W'])} {Y(0)} {X(L['W'])} {Y(L['H'])} {X(0)} {Y(L['H'])} {X(0)} {Y(0)}~{gid()}~0"]
for t in L['tracks']:
    sh.append(f"TRACK~{S(t['w'])}~2~{t['net']}~"+' '.join(f'{X(a)} {Y(b)}' for a,b in t['pts'])+f"~{gid()}~0")
import math
for x,y in L['holes']:
    sh.append(f"HOLE~{X(x)}~{Y(y)}~{S(0.3)}~{gid()}~0")
    c=' L '.join(f'{X(x+2.4*math.cos(i*math.pi/18))} {Y(y+2.4*math.sin(i*math.pi/18))}' for i in range(36))
    sh.append(f"SOLIDREGION~2~~M {c} Z~cutout~{gid()}~~~~0")
for c in L['comps']:
    xs=[q['x'] for q in c['pads']]; ys=[q['y'] for q in c['pads']]; cx=(min(xs)+max(xs))/2; cy=(min(ys)+max(ys))/2
    r0=c['ref']; lid[r0]=gid(); P=pk.get(r0,f"HDR-2.54_1X{len(c['pads'])}")
    a=[f"LIB~{X(cx)}~{Y(cy)}~package`{P}`spicePre`{re.sub('[0-9]','',r0)}`spiceSymbolName`{c['val']}`~~~{lid[r0]}~1~~0~0~~yes~~"]
    for q in c['pads']:
        x,y,r=X(q['x']),Y(q['y']),S(q['d']/2); pts=f'{x-r:.3f} {y-r:.3f} {x+r:.3f} {y-r:.3f} {x+r:.3f} {y+r:.3f} {x-r:.3f} {y+r:.3f}' if q['sq'] else ''
        a.append(f"PAD~{'RECT' if q['sq'] else 'ELLIPSE'}~{x}~{y}~{S(q['d'])}~{S(q['d'])}~11~{q['net']}~{q['n']}~{S(q['h']/2)}~{pts}~0~{gid()}~0~~Y~0~0~0.2~{x},{y}")
    sh.append('#@$'.join(a))
e=.5
area=f"M {X(e)} {Y(e)} L {X(L['W']-e)} {Y(e)} L {X(L['W']-e)} {Y(L['H']-e)} L {X(e)} {Y(L['H']-e)} Z"
sh.append(f"COPPERAREA~1~2~GND~{area}~{S(.65)}~solid~{gid()}~direct~yes~[]~~{S(1.0)}~~yes~0")
sh.append(f"SOLIDREGION~2~~M {X(56)} {Y(6.6)} L {X(75.5)} {Y(6.6)} L {X(75.5)} {Y(13.2)} L {X(56)} {Y(13.2)} Z~cutout~{gid()}~~~~0")
from shapely.geometry import Polygon,box as bx
def split(p):
    """decoupe un polygone troue en morceaux sans trou"""
    if not p.interiors: return [p]
    c=p.interiors[0].centroid; a,b,c2,d=p.bounds; out=[]
    for h in (bx(a-1,b-1,c.x,d+1),bx(c.x,b-1,c2+1,d+1)):
        q=p.intersection(h)
        for g in getattr(q,'geoms',[q]):
            if g.geom_type=='Polygon' and g.area>1e-4: out+=split(g)
    return out
for r in []:
    for g in split(Polygon(r[0],r[1:]).simplify(.01)):
        pass;sh.append('SOLIDREGION~3~~M '+' L '.join(f'{X(x)} {Y(y)}' for x,y in list(g.exterior.coords)[:-1])+f' Z~solid~{gid()}~~~~0')
_g=json.load(open(HERE+'/v4_geom.json'))
for r in _g['txt']+_g['cut']:
    for g in split(Polygon(r[0],r[1:]).simplify(.02)):
        sh.append('SOLIDREGION~2~~M '+' L '.join(f'{X(x)} {Y(y)}' for x,y in list(g.exterior.coords)[:-1])+f' Z~cutout~{gid()}~~~~0')
ref=json.load(open(r'H:\EasyEDA\projects\Onstep\PCB_Onstep_3.json',encoding='utf8'))
pcb={'head':{'docType':'3','editorVersion':'6.5.51','newgId':True,'c_para':{},'x':str(OX),'y':str(OY),'hasIdFlag':True,'importFlag':0,'transformList':''},
 'canvas':f'CA~1000~1000~#000000~yes~#FFFFFF~10~1000~1000~line~0.5~mm~3.5433~45~visible~0.5~{OX}~{OY}~1~yes','shape':sh,'layers':ref['layers'],'objects':ref['objects'],
 'BBox':{'x':OX,'y':OY,'width':S(L['W']),'height':S(L['H'])},'preference':{'hideFootprints':'','hideNets':''},
 'DRCRULE':{'Default':{'trackWidth':S(.9),'clearance':S(.45),'viaHoleDiameter':3.1496,'viaHoleD':1.1811},'isRealtime':True,'isDrcOnRoutingOrPlaceVia':False,'checkObjectToCopperarea':True,'showDRCRangeLine':True},'netColors':{}}
os.makedirs(HERE+'/../EasyEDA',exist_ok=True)
json.dump(pcb,open(HERE+'/../EasyEDA/PCB_MyFocuser_ESP32_V4.json','w',encoding='utf8'))
# ---------- SCHEMA
E=[]
def label(x,y,net,side):
    x2=x-40 if side=='L' else x+40
    E.append(f'W~{x} {y} {x2} {y}~#008800~1~0~none~{gid()}~0')
    E.append(f"N~{x2}~{y}~0~#0000FF~{net}~{gid()}~{'end' if side=='L' else 'start'}~{x2+(2 if side=='L' else -2)}~{y-2}~Arial~")
def sym(ref,x,y,left,right,w=100):
    c=next(q for q in L['comps'] if q['ref']==ref); n=max(len(left),len(right)); h=n*10+10; x0,y0=x-w/2,y-h/2
    x0=round(x0/10)*10;y0=round(y0/10)*10
    P=pk.get(ref,f"HDR-2.54_1X{len(c['pads'])}")
    a=[f"LIB~{x}~{y}~package`{P}`spicePre`{re.sub('[0-9]','',ref)}`spiceSymbolName`{c['val']}`~~0~{lid[ref]}~~~0~~yes~yes~~",
       f"T~N~{x0}~{y0-4}~0~#000080~Arial~~~~~comment~{c['val']}~1~start~{gid()}~0~",f"T~P~{x0}~{y0-13}~0~#000080~Arial~~~~~comment~{ref}~1~start~{gid()}~0~",
       f"R~{x0}~{y0}~2~2~{w}~{h}~#880000~1~0~none~{gid()}~0~"]
    for side,lst in(('L',left),('R',right)):
        for i,(num,nm,net) in enumerate(lst):
            py=y0+10+10*i
            if side=='L':
                px=x0-10; a.append(f"P~show~0~{num}~{px}~{py}~180~{gid()}~0^^{px}~{py}^^M {px} {py} h 10~#000000^^1~{px+13}~{py+3}~0~{nm}~start~~~#000000^^1~{px+8}~{py-1}~0~{num}~end~~~#000000^^0~{px+7}~{py}^^0~M {px+10} {py+3} L {px+13} {py} L {px+10} {py-3}")
            else:
                px=x0+w+10; a.append(f"P~show~0~{num}~{px}~{py}~0~{gid()}~0^^{px}~{py}^^M {px} {py} h -10~#000000^^1~{px-13}~{py+3}~0~{nm}~end~~~#000000^^1~{px-8}~{py-1}~0~{num}~start~~~#000000^^0~{px-7}~{py}^^0~M {px-10} {py+3} L {px-13} {py} L {px-10} {py-3}")
            if net: label(px,py,net,side)
            else: E.append(f'O~{px}~{py}~{gid()}~M {px-4} {py-4} L {px+4} {py+4} M {px+4} {py-4} L {px-4} {py+4}~#33cc33~0')
    E.insert(0,'#@$'.join(a))
def N(ref): return {q['n']:q['net'] for q in next(c for c in L['comps'] if c['ref']==ref)['pads']}
u=N('U1'); nl=['EN','VP/36','VN/39','D34','D35','D32','D33','D25','D26','D27','D14','D12','D13','GND','VIN']; nr=['D23','D22/SCL','TX0','RX0','D21/SDA','D19','D18','D5','TX2','RX2','D4','D2','D15','GND','3V3']
sym('U1',560,-420,[(i+1,nl[i],u[str(i+1)]) for i in range(15)],[(30-i,nr[i],u[str(30-i)]) for i in range(15)],140)
a=N('U2'); ln=['EN','MS1','MS2','MS3','RST','SLP','STEP','DIR']; rn=['GND','VDD','1B','1A','2A','2B','GND','VMOT']
sym('U2',260,-480,[(i+1,ln[i],a[str(i+1)]) for i in range(8)],[(16-i,rn[7-i],a[str(16-i)]) for i in range(8)])
a=N('U3'); sym('U3',420,-680,[(n,n,a[n]) for n in ('IN+.1','IN+.2','IN-.1','IN-.2')],[(n,n,a[n]) for n in ('OUT+.1','OUT+.2','OUT-.1','OUT-.2')],100)
def conn(ref,x,y,names): a=N(ref); sym(ref,x,y,[(i+1,nm,a[str(i+1)]) for i,nm in enumerate(names)],[],60)
conn('P1',180,-690,['12V-','12V+']); conn('J1',260,-310,['2B','2A','1A','1B']); conn('J2',860,-600,['GND','+ (3V3!)','VRx','VRy','SW'])
conn('J3',860,-480,['GND','VCC','SCL','SDA']); conn('J5',860,-310,['GND','DQ','3V3'])
def two(ref,x,y): a=N(ref); sym(ref,x,y,[(1,'1' if ref!='D1' else 'A',a['1'])],[(2,'2' if ref!='D1' else 'K',a['2'])],40)
two('D1',640,-690); two('C1',820,-690); two('R1',640,-240); two('R2',640,-180); two('ST1',820,-180)
fr=next(x for x in json.load(open(r'H:\EasyEDA\projects\Onstep\Onstep.json',encoding='utf8'))['schematics'][0]['dataStr']['shape'] if 'frame_lib_1' in x[:120])
E.append(f"T~L~60~-770~0~#000080~Arial~14pt~~~~comment~AstrOlivier Focuser V4 (fraisage) - ESP32 + A4988 + KY-023 (brochage myFocuserPro2 ESP32)~1~start~{gid()}~0~")
E.append(f"T~L~60~-60~0~#CC0000~Arial~9pt~~~~comment~MP1584 : regler la sortie a 5,0 V AVANT de brancher l ESP32. KY-023 alimente en 3V3 (jamais 5V : GPIO34/35).~1~start~{gid()}~0~")
ds={'head':{'docType':'1','editorVersion':'6.5.51','newgId':True,'c_para':{'Prefix Start':'1'},'c_spiceCmd':'null','hasIdFlag':True,'x':'0','y':'0','importFlag':0,'transformList':''},
 'canvas':'CA~1000~1000~#FFFFFF~yes~#CCCCCC~5~1000~1000~line~5~pixel~5~0~0','shape':[fr]+E,'BBox':{'x':0,'y':-806,'width':1149,'height':806},'colors':{}}
json.dump({'editorVersion':'6.5.51','docType':'5','title':'MyFocuser_ESP32_V4','description':'','colors':{},'schematics':[{'docType':'1','title':'Sheet_1','description':'','dataStr':ds}]},open(HERE+'/../EasyEDA/SCH_MyFocuser_ESP32_V4.json','w',encoding='utf8'))
