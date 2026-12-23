"""G-code Mach3 pour la Charly Robot - un seul programme, 3 outils.
  T1 javelot 20 deg pointe 0,2 : isolation, zone antenne, languettes entre pistes
  T2 foret 0,6                 : tous les trous
  T3 javelot 30 deg            : detourage du contour, passes de 0,3 mm, 4 ponts de maintien
Vue cote cuivre, origine X0 Y0 = coin BAS-GAUCHE de la carte, Z0 = surface du cuivre.
Trajectoires du CENTRE de l'outil (G40) : rien a regler dans la table d'outils.
usage : python mach3.py
"""
import os, math, json, io, re
from shapely.geometry import LineString, Point, Polygon, box
from shapely.ops import unary_union, linemerge
from shapely import affinity, make_valid
HERE = os.path.dirname(os.path.abspath(__file__))
OUT = os.path.join(HERE, '..', 'Fraisage_CharlyRobot')
# LE DESSIN DE REFERENCE est le circuit EasyEDA enregistre : plan de masse, pistes et pastilles tels qu'affiches
PCB = os.path.join(HERE, '..', 'EasyEDA', 'PCB_MyFocuser_ESP32_V4.json')
W, H = 94.0, 60.0
mm = lambda x, y: ((float(x) - 4000) * 0.254, (float(y) - 3000) * 0.254)
def pts(t):
    v = re.findall(r'-?[0-9.]+', t); return [mm(v[i], v[i + 1]) for i in range(0, len(v) - 1, 2)]
plan, nets, holes = [], {}, []
for s_ in json.load(io.open(PCB, encoding='utf-8-sig'))['shape']:
    p = s_.split('~')
    if p[0] == 'COPPERAREA':
        for poly in json.loads(p[10]):
            g = Polygon()
            for ring in (r for t in poly for r in t.split('M') if r.strip()):
                q = pts(ring)
                if len(q) > 2: g = g.symmetric_difference(make_valid(Polygon(q)))
            plan.append(g)
    elif p[0] == 'TRACK' and p[2] == '2':
        nets.setdefault(p[3], []).append(LineString(pts(p[4])).buffer(float(p[1]) * 0.254 / 2, 16))
    elif p[0] == 'HOLE':
        holes.append(mm(p[1], p[2]))
    elif p[0] == 'LIB':
        for k, q in enumerate(re.findall(r'PAD~[^#]*', s_)):
            q = q.split('~'); c = mm(q[2], q[3]); holes.append(c)
            g = Polygon(pts(q[10])) if q[1] == 'RECT' else Point(c).buffer(float(q[4]) * 0.254 / 2, 32)
            nets.setdefault(q[7] or f'NC{len(holes)}', []).append(g)
nets = {n: unary_union(g) for n, g in nets.items()}
plan = unary_union(plan)
board = box(0, 0, W, H); inner = box(0.5, 0.5, W - 0.5, H - 0.5)     # la bande du bord part au detourage
corners = unary_union([Point(x, y).buffer(3.0, 64) for x, y in ((4, 4), (90, 4), (4, 56), (90, 56))])
nets['GND'] = unary_union([nets['GND'], plan, corners.intersection(inner)])   # pas de rond autour des fixations
copper = unary_union(list(nets.values()))

TIP, ANG, DEPTH = 0.20, 20.0, 0.10
DIA = TIP + 2 * DEPTH * math.tan(math.radians(ANG / 2)); R = DIA / 2
FXY, FZ, SAFE, RPM = 400, 200, 2.0, 10000
ZTC = 20.0                               # changement d'outil : 20 mm au-dessus du milieu, arret M0
DRILL_Z = -1.8
# contour : javelot 30 deg (pointe supposee 0,3) ; cote 94 x 60 respectee sur la face composants (FR4 1,6)
CUT_Z, CUT_STEP, TAB_Z, TAB_LEN = -1.8, 0.3, -1.2, 5.0
CUT_OFF = 0.15 + 0.2 * math.tan(math.radians(15))

f = lambda v: f'{v:.4f}'.rstrip('0').rstrip('.')
flip = lambda g: affinity.scale(g, -1, -1, origin=(W / 2, H / 2))   # vue cote cuivre, Y vers le haut
cu = unary_union([flip(copper), board.difference(inner)])

def nn(items):
    out = []; pos = (W / 2, H / 2); items = list(items)
    while items:
        j = min(range(len(items)), key=lambda i: math.dist(pos, items[i][0]))
        out.append(items.pop(j)); pos = out[-1][-1]
    return out
def rings(g):
    return [list(r.simplify(0.002).coords) for p in getattr(g, 'geoms', [g]) if p.geom_type == 'Polygon' and not p.is_empty
            for r in [p.exterior] + list(p.interiors)]
def mill(path):
    out = [f'G0 X{f(path[0][0])} Y{f(path[0][1])}', f'G1 Z{-DEPTH:.3f} F{FZ}']
    out += [f'G1 X{f(x)} Y{f(y)} F{FXY}' if i == 0 else f'X{f(x)} Y{f(y)}' for i, (x, y) in enumerate(path[1:])]
    return out + [f'G0 Z{SAFE:.1f}']

# ---- isolation : centre outil a R du cuivre
iso = nn(rings(cu.buffer(R, 32).intersection(board)))
# ---- restes : tout ce que le dessin montre en noir et que le contournage laisse
black = inner.difference(cu)
def lines(g):
    g = [l for l in getattr(g, 'geoms', [g]) if l.geom_type == 'LineString' and l.length > 0]
    if not g: return []
    m = linemerge(g) if len(g) > 1 else g[0]
    return [list(l.simplify(0.003).coords) for l in getattr(m, 'geoms', [m])]
left = black.difference(unary_union([LineString(q).buffer(R, 8) for q in iso]))
restes = []; step = 0.8 * DIA; k = 1
polys = lambda g: [p for p in getattr(g, 'geoms', [g]) if p.geom_type == 'Polygon' and p.area > 0.004]
while polys(left) and k < 60:
    front = cu.buffer(R + k * step, 16).boundary.intersection(unary_union(polys(left)).buffer(0.9 * R, 8))
    new = [q for q in lines(front) if LineString(q).length > 0.15]
    if new:
        restes += new; left = left.difference(unary_union([LineString(q).buffer(R, 8) for q in new]))
    k += 1
    if cu.buffer(R + (k - 1) * step, 8).contains(black): break
allowed = board.difference(cu.buffer(R - 0.002, 32))          # positions permises du centre : jamais mordre le cuivre
for _ in range(4):
    new = []
    for p in polys(left):
        if p.area < 0.01: continue
        new += [q for q in lines(p.exterior.intersection(allowed)) if LineString(q).length > 0.05]
    if not new: break
    restes += new; left = left.difference(unary_union([LineString(q).buffer(R, 8) for q in new]))
restes = nn(restes)

def change(t, name):
    return [f'(---- {name} ----)', f'G0 Z{ZTC:.0f}', f'G0 X{f(W / 2)} Y{f(H / 2)}', 'M5', f'T{t}',
            f'M0 (monter T{t} sur la cale de {ZTC:.0f} mm, puis depart cycle)', f'S{RPM} M3', 'G4 P3', f'G0 Z{SAFE:.1f}']

g = ['%', '(AstrOlivier Focuser V4 - Charly Robot / Mach3 - carte 94 x 60)',
     '(X0 Y0 = coin BAS-GAUCHE vu cote cuivre, Z0 = surface du cuivre)',
     '(T1 javelot 20 deg pointe 0.2 / T2 foret 0.6 / T3 javelot 30 deg contour)',
     'G21 G90 G17 G40 G49 G80 G94 G64']
g += change(1, 'T1 javelot 20 deg pointe 0.2 : isolation')
for q in iso: g += mill(q)
g += ['(restes : tout le noir du dessin EasyEDA)']
for q in restes: g += mill(q)

g += change(2, 'T2 foret 0.6 mm : percages')
pts = nn([[(W - x, H - y)] for x, y in holes])
for (x, y), in pts:
    g += [f'G0 X{f(x)} Y{f(y)}', f'G1 Z{DRILL_Z:.2f} F{FZ}', f'G0 Z{SAFE:.1f}']

g += change(3, 'T3 javelot 30 deg : contour, 4 ponts')
o = CUT_OFF
corners = [(-o, -o), (W + o, -o), (W + o, H + o), (-o, H + o), (-o, -o)]
z = 0.0
g += [f'G0 X{f(-o)} Y{f(-o)}']
while z > CUT_Z + 1e-6:
    z = max(CUT_Z, z - CUT_STEP)
    g += [f'(passe Z{z:.2f})', f'G1 Z{z:.3f} F{FZ}']
    for a, b in zip(corners, corners[1:]):
        if z < TAB_Z - 1e-6:                                   # pont au milieu de chaque cote
            L = math.dist(a, b); u = ((b[0] - a[0]) / L, (b[1] - a[1]) / L)
            p = lambda s: (a[0] + u[0] * s, a[1] + u[1] * s)
            s0, s1 = p((L - TAB_LEN) / 2), p((L + TAB_LEN) / 2)
            g += [f'G1 X{f(s0[0])} Y{f(s0[1])} F{FXY}', f'G1 Z{TAB_Z:.3f} F{FZ}', f'G1 X{f(s1[0])} Y{f(s1[1])} F{FXY}',
                  f'G1 Z{z:.3f} F{FZ}']
        g += [f'G1 X{f(b[0])} Y{f(b[1])} F{FXY}']
g += [f'G0 Z{ZTC:.0f}', f'G0 X{f(W / 2)} Y{f(H / 2)}', 'M5', 'M30', '%']

fn = os.path.join(OUT, '5_MACH3_AstrOlivier_V4_3outils.tap')
open(fn, 'w', newline='\r\n').write('\n'.join(g) + '\n')
ln = lambda qs: sum(LineString(q).length for q in qs)
for n, qs in (('isolation', iso), ('restes', restes)):
    print(f'{n} : {len(qs)} passes, {ln(qs)/1000:.2f} m ~ {ln(qs)/FXY:.1f} min')
print(f'noir restant non usinable : {sum(p.area for p in polys(left)):.2f} mm2')
print(f'percages : {len(pts)} ; coupe javelot {DIA:.3f} mm ; contour {2*(W+H)*6/1000:.2f} m ~ {2*(W+H)*6/FXY:.1f} min ; {len(g)} lignes')
