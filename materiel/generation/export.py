import json, os, math
from shapely.geometry import Point, LineString, Polygon, box, MultiPolygon
from shapely.ops import unary_union
from shapely import affinity
from matplotlib.textpath import TextPath
from matplotlib.font_manager import FontProperties
import ezdxf
HERE=os.path.dirname(os.path.abspath(__file__)); OUT=os.path.join(HERE,'..','xTool'); os.makedirs(OUT,exist_ok=True)
L=json.load(open(os.path.join(HERE,'layout.json'))); W,H=L['W'],L['H']
PILOT=0.5   # trou pilote (mm) grave au centre des pastilles, pour guider le foret
POUR=0.65   # isolement plan de masse
MINW=0.3    # largeur mini de cuivre du plan
def pad(q,g=0):
    r=q['d']/2+g
    return box(q['x']-r,q['y']-r,q['x']+r,q['y']+r) if q['sq'] else Point(q['x'],q['y']).buffer(r,32)
pads=[dict(q,ref=c['ref']) for c in L['comps'] for q in c['pads']]
net={}; items=[]
for q in pads: items.append((q['net'] or f"NC_{q['ref']}.{q['n']}",pad(q),f"{q['ref']}.{q['n']}"))
for t in L['tracks']: items.append((t['net'],LineString(t['pts']).buffer(t['w']/2,16),'piste'))
for n,g,_ in items: net.setdefault(n,[]).append(g)
net={n:unary_union(g) for n,g in net.items()}
# --- DRC
names=list(net); mind=(9,)
for i,a in enumerate(names):
    for b in names[i+1:]:
        d=net[a].distance(net[b])
        if d<mind[0]: mind=(d,a,b)
        if d<0.6: print('DRC !',a,b,round(d,3))
print('isolement mini',round(mind[0],3),mind[1:])
board=box(0,0,W,H)
# --- connectivite
st=[c for c in L['comps'] if c['ref'].startswith('ST')]
for n,g in net.items():
    if n.startswith('NC_'): continue
    k=1 if g.geom_type=='Polygon' else len(g.geoms)
    extra=sum(1 for c in st if c['pads'][0]['net']==n)
    print(f'{n:6s} ilots={k}', 'OK' if k==1 else ('via strap' if k==1+extra else '***** OUVERT'))
# --- plan de masse
pour=board.buffer(-0.5)
for n,g in net.items():
    if n!='GND': pour=pour.difference(g.buffer(POUR,16))
for x,y in L['holes']: pour=pour.difference(Point(x,y).buffer(L['holeR']+0.6,32))
raw=pour
for q in pads:
    if q['net']=='GND':                                             # frein thermique 4 bras
        pour=pour.difference(pad(q,0.45)); r=q['d']/2+0.9
        x,y=q['x'],q['y']; cr=unary_union([LineString([(x-r,y),(x+r,y)]),LineString([(x,y-r),(x,y+r)])]).buffer(0.45)
        pour=pour.union(cr.intersection(raw))
txt=lambda s,x,y,h,mir=False: None
def text(s,x,y,h,mirror=False):
    tp=TextPath((0,0),s,size=10,prop=FontProperties(family='DejaVu Sans',weight='bold'))
    polys=[Polygon(p) for p in tp.to_polygons() if len(p)>3]
    g=Polygon()
    for p in polys: g=g.symmetric_difference(p.buffer(0))
    a=g.bounds; k=h/(a[3]-a[1])
    g=affinity.scale(g,k*(-1 if mirror else 1),-k,origin=(0,0)); a=g.bounds
    return affinity.translate(g,x-(a[0]+a[2])/2,y-(a[1]+a[3])/2)
# texte cuivre : ecrit en miroir vu composants => lisible vu cote cuivre
pour=pour.difference(box(56,6.6,75.5,13.2))  # degagement antenne WiFi
pour=pour.buffer(-MINW/2).buffer(MINW/2,8)
gnd=net['GND']
allp=list(getattr(pour,'geoms',[pour])); parts=[g for g in allp if g.intersects(gnd)]
dead=[g for g in allp if not g.intersects(gnd) and g.area>6]; print('ilots flottants remplis (mm2):',[round(g.area,1) for g in dead])
pour=unary_union(parts)
import cusilk
T=cusilk.build(L,pads,unary_union([pour]+dead))
open(os.path.join(HERE,'cusilk.json'),'w').write(json.dumps([[list(p.exterior.coords)]+[list(i.coords) for i in p.interiors] for p in T.geoms]))
cu=dict(net); cu['_FLOTTANT']=unary_union(dead).difference(T); cu['GND']=unary_union([gnd,pour]).difference(T)
gg=cu['GND']; gp=list(getattr(gg,'geoms',[gg])); print('GND+plan ilots:',len(gp),[round(g.area,1) for g in gp])
for q in pads:
    if q['net']=='GND': print('  ',q['ref'],q['n'],'ilot',[i for i,g in enumerate(gp) if g.contains(Point(q['x'],q['y']))])
m2=9
for n,g in net.items():
    if n!='GND': m2=min(m2,g.distance(cu['GND']))
    m2=min(m2,g.distance(cu['_FLOTTANT'])) if dead else m2
print('isolement mini plan/autres',round(m2,3)); assert m2>0.6
mainp=[[i for i,g in enumerate(gp) if g.contains(Point(q['x'],q['y']))] for q in pads if q['net']=='GND']
print('ilots GND porteurs de pastilles:',sorted({m[0] for m in mainp}),'(2 attendus, relies par ST1)'); assert len({m[0] for m in mainp})==2
assert all(T.distance(g)>0.3 for n,g in net.items() if n!='GND')
cov=unary_union(list(cu.values()))
for q in pads: cov=cov.difference(Point(q['x'],q['y']).buffer(PILOT/2,16))
for x,y in L['holes']: pass
def polys(g): return [p for p in getattr(g,'geoms',[g]) if p.geom_type=='Polygon' and p.area>1e-4]
def ring(c): return 'M'+' L'.join(f'{x:.4f},{y:.4f}' for x,y in list(c)[:-1])+' Z'
def path(g): return ' '.join(ring(p.exterior.coords)+' '+' '.join(ring(i.coords) for i in p.interiors) for p in polys(g))
mir=lambda g: affinity.scale(g,-1,1,origin=(W/2,0))
def svg(fn,body,w=W,h=H): open(os.path.join(OUT,fn),'w',encoding='utf8').write(f'<?xml version="1.0" encoding="UTF-8"?>\n<svg xmlns="http://www.w3.org/2000/svg" width="{w}mm" height="{h}mm" viewBox="0 0 {w} {h}">\n{body}\n</svg>\n')
F=lambda g,c='#000000': f'<path fill="{c}" fill-rule="evenodd" stroke="none" d="{path(g)}"/>'
O=lambda g,c='#ff0000',w=.1: f'<path fill="none" stroke="{c}" stroke-width="{w}" d="{path(g)}"/>'
holes=unary_union([Point(q['x'],q['y']).buffer(q['h']/2,32) for q in pads]+[Point(x,y).buffer(L['holeR'],32) for x,y in L['holes']])
edge=board.difference(unary_union([Point(x,y).buffer(L['holeR'],32) for x,y in L['holes']]))
etch=board.difference(cov)
svg('1_CUIVRE_MIROIR_a-graver.svg',F(mir(etch)))
svg('1bis_CUIVRE_MIROIR_pistes-positif.svg',F(mir(cov)))
svg('2_PERCAGE_MIROIR.svg',O(mir(holes))+O(board,'#0000ff'))
svg('0_TOUT-EN-UN_MIROIR.svg',F(mir(etch))+O(mir(holes))+O(mir(edge),'#0000ff'))
svg('3_CONTOUR_MIROIR.svg',O(mir(edge)))
# serigraphie cote composants (non miroir)
import silk as SK
SILK=SK.build(L,pads)
dots=''.join(f'<circle cx="{q["x"]:.3f}" cy="{q["y"]:.3f}" r="0.5" fill="none" stroke="#00aa00" stroke-width="0.1"/>' for q in pads)
svg('4_SERIGRAPHIE_composants_NON-miroir.svg',F(SILK)+O(edge,'#0000ff',.1))
svg('4bis_SERIGRAPHIE_avec-pastilles.svg',F(SILK)+dots+O(edge,'#0000ff',.1))
open(os.path.join(HERE,'silk.json'),'w').write(json.dumps([[list(p.exterior.coords)]+[list(i.coords) for i in p.interiors] for p in polys(SILK)]))
# plan d'ensemble (controle visuel, vue composants, cuivre par transparence)
svg('../controle_vue_composants.svg',f'<rect width="{W}" height="{H}" fill="#f4e9c8"/>'+F(cu['GND'],'#8fb5d8')+F(unary_union([g for n,g in cu.items() if n!='GND']),'#2060c0')+F(holes,'#fff')+F(SILK,'#111')+O(edge,'#f00',.2))
# DXF
for fn,gs in(('1_CUIVRE_MIROIR.dxf',[('CUIVRE',mir(cov))]),('2_3_PERCAGE_CONTOUR_MIROIR.dxf',[('PERCAGE',mir(holes)),('CONTOUR',mir(edge))])):
    d=ezdxf.new('R2010',setup=False); d.units=ezdxf.units.MM; ms=d.modelspace()
    for lay,g in gs:
        d.layers.add(lay)
        for q in polys(g):
            for r in [q.exterior]+list(q.interiors): ms.add_lwpolyline([(x,H-y) for x,y in list(r.coords)[:-1]],close=True,dxfattribs={'layer':lay})
    d.saveas(os.path.join(OUT,fn))
# PDF 1:1 (verif papier)
from reportlab.pdfgen import canvas
from reportlab.lib.units import mm
from reportlab.lib.pagesizes import A4
c=canvas.Canvas(os.path.join(HERE,'..','verif_papier_1-1.pdf'),pagesize=A4)
def draw(g,ox,oy,fill=1):
    p=c.beginPath()
    for q in polys(g):
        for r in [q.exterior]+list(q.interiors):
            cc=list(r.coords); p.moveTo((ox+cc[0][0])*mm,(oy+H-cc[0][1])*mm)
            for x,y in cc[1:-1]: p.lineTo((ox+x)*mm,(oy+H-y)*mm)
            p.close()
    c.drawPath(p,fill=fill,stroke=0 if fill else 1,fillMode=0)
c.setLineWidth(.3); c.setFont('Helvetica',10)
c.drawString(20*mm,282*mm,"Imprimer a 100 % (aucun ajustement). Verifier la regle : 50 mm.")
c.line(20*mm,276*mm,70*mm,276*mm)
for k in range(0,51,10): c.line((20+k)*mm,274.5*mm,(20+k)*mm,277.5*mm)
c.drawString(20*mm,268*mm,"A) Vue COMPOSANTS : poser les composants dessus pour verifier les entraxes")
draw(holes,20,205,0); draw(SILK,20,205,1); draw(edge,20,205,0)
c.drawString(20*mm,195*mm,"B) Vue COTE CUIVRE (miroir) : identique a ce que le laser doit laisser en cuivre")
draw(mir(cov),20,130,1); draw(mir(edge),20,130,0)
c.save()
from collections import Counter
print(Counter(q['h'] for q in pads)); print('carte',W,'x',H)
json.dump({'pour':[[list(q.exterior.coords)]+[list(i.coords) for i in q.interiors] for q in polys(pour)]},open(os.path.join(HERE,'pour.json'),'w'))
