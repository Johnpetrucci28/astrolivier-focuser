"""AstrOlivier Focuser V4 - version FRAISAGE (Charly Robot, fraise javelot)
Meme placement / routage que V3. Plan de masse plein sans freins thermiques,
textes peu nombreux et grands, graves EN CREUX dans le plan, lisibles cote cuivre.
Sorties : ../Fraisage_CharlyRobot/  (Gerber + Excellon + DXF/HPGL + controles)
"""
import json, os, math, sys
from shapely.geometry import Point, LineString, Polygon, box, MultiPolygon
from shapely.ops import unary_union
from shapely import affinity
from shapely.prepared import prep
from matplotlib.textpath import TextPath
from matplotlib.font_manager import FontProperties

HERE = os.path.dirname(os.path.abspath(__file__)); R = os.path.join(HERE, '..')
OUT = os.path.join(R, 'Fraisage_CharlyRobot'); os.makedirs(OUT, exist_ok=True)
L = json.load(open(os.path.join(HERE, 'layout.json'))); W, H = L['W'], L['H']
CLR = 0.65       # isolement mini du plan de masse
TOOL = float(sys.argv[1]) if len(sys.argv) > 1 else 0.25   # largeur de coupe javelot (mm)
EDGE = 0.6       # cuivre retire le long du bord

BLACK = FontProperties(fname=r'C:\Windows\Fonts\seguibl.ttf')
TITLE = FontProperties(fname=r'C:\Windows\Fonts\seguibli.ttf')

def text(s, h, f=BLACK, width=None):
    """polygone du texte, hauteur de capitale h, centre en (0,0), y vers le bas"""
    cap = TextPath((0, 0), 'H', size=100, prop=f).get_extents().height
    g = Polygon()
    for p in TextPath((0, 0), s, size=100, prop=f).to_polygons():
        if len(p) > 3: g = g.symmetric_difference(Polygon(p).buffer(0))
    k = h / cap; a = g.bounds
    if width: k = width / (a[2] - a[0])
    g = affinity.scale(g, k, -k, origin=(0, 0)); a = g.bounds
    return affinity.translate(g, -(a[0] + a[2]) / 2, -(a[1] + a[3]) / 2)

# ------------------------------------------------------------------ cuivre
def pad(q, g=0):
    r = q['d'] / 2 + g
    return box(q['x'] - r, q['y'] - r, q['x'] + r, q['y'] + r) if q['sq'] else Point(q['x'], q['y']).buffer(r, 32)
pads = [dict(q, ref=c['ref']) for c in L['comps'] for q in c['pads']]
net = {}
for q in pads: net.setdefault(q['net'] or f"NC_{q['ref']}.{q['n']}", []).append(pad(q))
for t in L['tracks']: net.setdefault(t['net'], []).append(LineString(t['pts']).buffer(t['w'] / 2, 16))
net = {n: unary_union(g) for n, g in net.items()}
board = box(0, 0, W, H)
mholes = [Point(x, y).buffer(L['holeR'], 32) for x, y in L['holes']]

pour = board.buffer(-EDGE, join_style=2)
for n, g in net.items():
    if n != 'GND': pour = pour.difference(g.buffer(CLR, 16))
# fixations : pas de rond degage autour, simple percage (demande)
ZONES = [box(56, 6.6, 75.5, 13.2)]                            # sans cuivre, videe : antenne WiFi
pour = pour.difference(ZONES[0])
# de part et d'autre de l'ESP32 : on retire seulement les languettes de masse entre les pistes
SIDES = unary_union([Polygon([(33, 14), (39.75, 11.25), (40.5, 9.5), (42, 9.5), (53, 20.6), (53, 23.25), (53, 38.5), (39.7, 38.5), (38.75, 25.75), (31.5, 18.5)]),
         Polygon([(78.4, 13), (80.5, 13.25), (87, 19.7), (87, 23.6), (82.5, 31.5), (82.5, 47), (79.6, 47), (79.6, 40), (78.4, 40)])])
pour = pour.buffer(-0.4).buffer(0.4, 8)                      # pas de cuivre plus fin que 0,8 mm
CUT = SIDES.difference(pour.buffer(-1.0).buffer(1.0, 8))     # a cote de l'ESP32 : masse de moins de 2 mm retiree
PLEIN = pour
pour = pour.difference(CUT)
# retouches faites a la main dans EasyEDA (cuivre remis / zones videes en plus)
_r = json.load(open(os.path.join(HERE, 'retouches.json')))
_g = lambda k: unary_union([Polygon(q[0], q[1:]).buffer(0) for q in _r[k]])
REMIS = _g('cuivre_remis')
pour = unary_union([pour, PLEIN.intersection(REMIS)]).difference(_g('vide_ajoute'))
gnd = net['GND']
allp = list(getattr(pour, 'geoms', [pour]))
dead = unary_union([g for g in allp if not g.intersects(gnd) and g.area > 4])   # zones enfermees : cuivre flottant
pour = unary_union([g for g in allp if g.intersects(gnd)])

# ------------------------------------------------------------------ textes en creux
keep = unary_union([Point(q['x'], q['y']).buffer(q['d'] / 2 + 0.7) for q in pads])
free = prep(unary_union([pour, dead]).difference(keep).buffer(-0.3)); placed = []; T = []; fail = []
def put(g, x, y, maxd=3, rot=0):
    g = affinity.rotate(g, rot, origin=(0, 0))
    g = affinity.scale(g, -1, 1, origin=(0, 0))               # miroir : lisible cote cuivre
    b = g.bounds
    for r in range(0, int(maxd * 5) + 1):
        cand = sorted({(i * .2, j * .2) for i in range(-r, r + 1) for j in range(-r, r + 1) if max(abs(i), abs(j)) == r}, key=lambda d: math.hypot(*d))
        for dx, dy in cand:
            h = affinity.translate(g, x + dx, y + dy)
            hb = box(*h.bounds).buffer(.25)
            if free.contains(hb) and not any(hb.intersects(p) for p in placed):
                placed.append(hb); T.append(h); return True
    return False
def lab(s, x, y, h=2.0, maxd=3, rot=0):
    for k in (1, .9, .8):
        if put(text(s, h * k), x, y, maxd, rot): return
    fail.append(s)

# marque AstrOlivier sous l'ESP32 (cote cuivre, entre les deux rangees)
def saturn():
    d = Point(0, 0).buffer(2.3, 48)
    ell = affinity.rotate(affinity.scale(Point(0, 0).buffer(1, 64), 5.6, 1.6), -20)
    ine = affinity.rotate(affinity.scale(Point(0, 0).buffer(1, 64), 4.5, 0.95), -20)
    rg = ell.difference(ine)
    ax = math.radians(-20); ux, uy = math.cos(ax), math.sin(ax); vx, vy = -uy, ux
    half = Polygon([(9 * ux, 9 * uy), (-9 * ux, -9 * uy), (-9 * ux - 9 * vx, -9 * uy - 9 * vy), (9 * ux - 9 * vx, 9 * uy - 9 * vy)])
    front = rg.difference(half); back = rg.intersection(half)
    return unary_union([d.difference(front.buffer(.5)), front, back.difference(d.buffer(.5))])
logo = unary_union([affinity.translate(saturn(), 0, -8.5),
                    text('AstrOlivier', 4.2, TITLE, width=20),
                    affinity.translate(text('FOCUSER', 2.6), 0, 5.6)])
if not put(logo, 65.7, 31, 6): fail.append('LOGO')

lab('12V', 7.6, 37.4, 2.6, 3); lab('+', 11.4, 47.6, 3.4, 1.2); lab('-', 11.4, 42.5, 3.4, 1.2)
lab('MOTEUR', 8.5, 20.0, 2.0, 2)
for n, y in (('2B', 33.32), ('2A', 30.78), ('1A', 28.24), ('1B', 25.7)): lab(n, 5.2, y, 2.0, .8)
lab('OLED', 87.5, 11.6, 2.0, 3); lab('TEMP', 87.5, 40.6, 2.0, 3)
# legendes groupees (ordre des broches lu cote cuivre, de la pastille carree vers l'autre bout)
lab('OLED : GND VCC SCL SDA', 69.5, 3.0, 1.8, 2)
lab('GND DQ 3V3', 68.0, 50.0, 1.8, 3)
lab('JOYSTICK', 11.8, 9.6, 2.0, 2); lab('GND 3V3 X Y SW', 11.8, 13.6, 1.8, 2)
lab('A4988', 33.3, 31.5, 2.2, 3, rot=90)
lab('USB', 58.0, 55.0, 2.0, 2)
lab('V4', 88.5, 30.5, 2.0, 3)
print('textes non places :', fail)
TXT = unary_union(T)

# ------------------------------------------------------------------ cuivre final + controles
cu = dict(net); cu['GND'] = unary_union([gnd, pour]).difference(TXT); cu['_FLOTTANT'] = dead.difference(TXT)
copper = unary_union(list(cu.values()))
pilot = unary_union([Point(q['x'], q['y']).buffer(0.25, 16) for q in pads])
n_isl = len(getattr(copper, 'geoms', [copper]))
grown = copper.buffer(TOOL / 2 - 1e-3, 16)
n_grow = len(getattr(grown, 'geoms', [grown]))
mind = min(cu[a].distance(cu[b]) for i, a in enumerate(cu) for b in list(cu)[i + 1:])
print(f'ilots cuivre {n_isl} -> apres passage fraise {TOOL} mm : {n_grow} (les compteurs de lettres peuvent fusionner, sans importance)  isolement mini {mind:.3f} mm')
owners = [{n for n, g in cu.items() if g.intersects(isl)} for isl in getattr(grown, 'geoms', [grown])]
assert mind > TOOL and all(len(o) == 1 for o in owners), [o for o in owners if len(o) > 1]
print('aucune fusion entre equipotentielles apres passage de la fraise : OK')
gp = list(getattr(cu['GND'], 'geoms', [cu['GND']]))
gi = sorted({next(i for i, g in enumerate(gp) if g.contains(Point(q['x'], q['y']))) for q in pads if q['net'] == 'GND'})
print('ilots GND portant des pastilles :', gi, '(2 = relies par le strap ST1)')
thin = copper.difference(copper.buffer(-0.2).buffer(0.2))
print('cuivre plus fin que 0,4 mm (mm2) :', round(thin.area, 3))

# ------------------------------------------------------------------ trajectoires d'isolation (vue composants)
def rings(g):
    for p in getattr(g, 'geoms', [g]):
        if p.geom_type != 'Polygon': continue
        yield list(p.exterior.coords)
        for i in p.interiors: yield list(i.coords)
paths = []
inner = board.buffer(-TOOL / 2 + 1e-3)
for k, off in enumerate((TOOL / 2, TOOL / 2 + 0.75 * TOOL)):
    g = copper.buffer(off, 16).intersection(inner) if k else copper.buffer(off, 16)
    for r in rings(g):
        ls = LineString(r).simplify(0.005)
        if ls.length > 0.3: paths.append([(round(x, 4), round(y, 4)) for x, y in ls.coords])
cut_len = sum(LineString(p).length for p in paths)
print(f'trajectoires : {len(paths)} boucles, {cut_len/1000:.2f} m')

drills = [(q['x'], q['y'], q['h']) for q in pads] + [(x, y, 0.6) for x, y in L['holes']]     # fixations : avant-trou 0,6 (degagement cuivre pour M3 conserve)

# ------------------------------------------------------------------ ecritures
MIR = lambda x, y: (W - x, H - y)      # vue cote cuivre, Y vers le haut, origine coin bas-gauche
TOP = lambda x, y: (x, H - y)          # vue composants (convention Gerber), Y vers le haut
def polys(g): return [p for p in getattr(g, 'geoms', [g]) if p.geom_type == 'Polygon' and p.area > 1e-5]

# --- Gerber RS-274X (couche cuivre DESSOUS, vue de dessus comme tout Gerber)
def split(p):
    if not p.interiors: return [p]
    c = p.interiors[0].centroid; a, b, c2, d = p.bounds; out = []
    for hh in (box(a - 1, b - 1, c.x, d + 1), box(c.x, b - 1, c2 + 1, d + 1)):
        q = p.intersection(hh)
        for g in getattr(q, 'geoms', [q]):
            if g.geom_type == 'Polygon' and g.area > 1e-6: out += split(g)
    return out
def gco(x, y): X, Y = TOP(x, y); return f'X{round(X*1e6)}Y{round(Y*1e6)}'
def gerber(fn, func, body):
    open(os.path.join(OUT, fn), 'w', newline='\n').write(
        f'%TF.GenerationSoftware,AstrOlivier,fraisage.py,4*%\n%TF.FileFunction,{func}*%\n%FSLAX46Y46*%\n%MOMM*%\n%LPD*%\n'
        '%ADD10C,0.100000*%\n' + body + 'M02*\n')
b = 'G01*\n'
for p in polys(copper):
    for s in split(p):
        c = list(s.exterior.coords)
        b += 'G36*\n' + gco(*c[0]) + 'D02*\n' + ''.join(gco(*q) + 'D01*\n' for q in c[1:]) + 'G37*\n'
gerber('AstrOlivier_Focuser-B_Cu.gbl', 'Copper,L2,Bot', b)
c = [(0, 0), (W, 0), (W, H), (0, H), (0, 0)]
gerber('AstrOlivier_Focuser-Edge_Cuts.gm1', 'Profile,NP', 'D10*\n' + gco(*c[0]) + 'D02*\n' + ''.join(gco(*q) + 'D01*\n' for q in c[1:]))
# --- Excellon
from collections import defaultdict
tools = defaultdict(list)
for x, y, d in drills: tools[round(d, 2)].append((x, y))
e = 'M48\n; AstrOlivier Focuser V4 - percages, mm, vue composants\nMETRIC,TZ\nFMAT,2\n'
for i, d in enumerate(sorted(tools), 1): e += f'T{i}C{d:.3f}\n'
e += '%\nG90\nG05\n'
for i, d in enumerate(sorted(tools), 1):
    e += f'T{i}\n' + ''.join(f'X{TOP(x,y)[0]:.3f}Y{TOP(x,y)[1]:.3f}\n' for x, y in tools[d])
open(os.path.join(OUT, 'AstrOlivier_Focuser-PTH.drl'), 'w', newline='\n').write(e + 'T0\nM30\n')

# --- DXF cote cuivre (miroir) : calques ISOLATION / PERCAGE_xx / CONTOUR / CUIVRE
import ezdxf
d = ezdxf.new('R2010', setup=False); d.units = ezdxf.units.MM; ms = d.modelspace()
for lay, col in (('ISOLATION', 1), ('CONTOUR', 5), ('CUIVRE', 8)): d.layers.add(lay, color=col)
for p in paths: ms.add_lwpolyline([MIR(x, y) for x, y in p], close=True, dxfattribs={'layer': 'ISOLATION'})
ms.add_lwpolyline([MIR(x, y) for x, y in c[:-1]], close=True, dxfattribs={'layer': 'CONTOUR'})
for r in rings(copper): ms.add_lwpolyline([MIR(x, y) for x, y in r[:-1]], close=True, dxfattribs={'layer': 'CUIVRE'})
for dd in sorted(tools):
    lay = f'PERCAGE_{dd:.1f}'.replace('.', ','); d.layers.add(lay, color=3)
    for x, y in tools[dd]:
        ms.add_circle(MIR(x, y), dd / 2, dxfattribs={'layer': lay}); ms.add_point(MIR(x, y), dxfattribs={'layer': lay})
d.saveas(os.path.join(OUT, '1_CHARLY_cote-cuivre_MIROIR.dxf'))

# --- HPGL (40 unites / mm) cote cuivre : SP1 isolation, SP2 contour, SP3.. percages par diametre
hp = lambda x, y: f'{round(MIR(x,y)[0]*40)},{round(MIR(x,y)[1]*40)}'
def plt(fn, pens):
    s = 'IN;PA;'
    for sp, items in pens:
        s += f'SP{sp};'
        for kind, pts in items:
            if kind == 'line': s += f'PU{hp(*pts[0])};PD' + ','.join(hp(*q) for q in pts[1:]) + ';'
            else: s += f'PU{hp(*pts)};PD;PU;'
    open(os.path.join(OUT, fn), 'w', newline='\n').write(s + 'PU;SP0;\n')
plt('2_CHARLY_isolation_cote-cuivre_MIROIR.plt', [(1, [('line', p) for p in paths])])
plt('3_CHARLY_percage_cote-cuivre_MIROIR.plt', [(i + 3, [('pt', q) for q in tools[dd]]) for i, dd in enumerate(sorted(tools))])
plt('4_CHARLY_contour-carte_cote-cuivre_MIROIR.plt', [(2, [('line', c)])])

# --- apercus SVG
def path(g, f=lambda x, y: (x, y)):
    return ' '.join('M' + ' L'.join('%.3f,%.3f' % f(x, y) for x, y in r[:-1]) + ' Z' for r in rings(g))
mx = lambda x, y: (W - x, y)
svg = lambda fn, body: open(os.path.join(OUT, fn), 'w', encoding='utf8').write(
    f'<?xml version="1.0" encoding="UTF-8"?>\n<svg xmlns="http://www.w3.org/2000/svg" width="{W}mm" height="{H}mm" viewBox="-2 -2 {W+4} {H+4}">\n{body}\n</svg>\n')
dr = ''.join(f'<circle cx="{W-x:.3f}" cy="{y:.3f}" r="{dd/2:.3f}" fill="#fff"/>' for x, y, dd in drills)
tp = ''.join('<path fill="none" stroke="#d00" stroke-width="%.3f" d="M%s Z"/>' % (TOOL, ' L'.join('%.3f,%.3f' % (W - x, y) for x, y in p)) for p in paths)
svg('APERCU_cote-cuivre.svg', f'<rect x="-2" y="-2" width="{W+4}" height="{H+4}" fill="#5a4a2a"/><rect width="{W}" height="{H}" fill="#c9a36b"/>'
    f'<path fill="#e8833a" fill-rule="evenodd" d="{path(copper, mx)}"/>{tp}{dr}')
svg('APERCU_cuivre_seul_cote-cuivre.svg', f'<rect x="-2" y="-2" width="{W+4}" height="{H+4}" fill="#fff"/><rect width="{W}" height="{H}" fill="none" stroke="#00f" stroke-width=".1"/>'
    f'<path fill="#000" fill-rule="evenodd" d="{path(copper, mx)}"/>{dr}')
json.dump({'cut': [[list(p.exterior.coords)] + [list(i.coords) for i in p.interiors] for p in polys(unary_union([CUT, copper.buffer(1.0, 16).buffer(-1.0, 16).difference(copper).intersection(SIDES)]).buffer(0.05).difference(ZONES[0]))],
           'copper': [[list(p.exterior.coords)] + [list(i.coords) for i in p.interiors] for p in polys(cu['GND'])],
           'txt': [[list(p.exterior.coords)] + [list(i.coords) for i in p.interiors] for p in polys(TXT)],
           'pour': [[list(p.exterior.coords)] + [list(i.coords) for i in p.interiors] for p in polys(pour)]},
          open(os.path.join(HERE, 'v4_geom.json'), 'w'))
from collections import Counter
print('percages :', dict(Counter(round(dd, 2) for _, _, dd in drills)))
