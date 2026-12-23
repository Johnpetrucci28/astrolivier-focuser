"""G-code Mach3 : isolation par CONTOURNAGE du cuivre avec compensation de rayon G41.
Fraise javelot 30 deg, pointe 0,3 mm. Le programme decrit le BORD DU CUIVRE ; Mach3 decale
l'outil du rayon pris dans sa table d'outils (T1). Vue cote cuivre (miroir), origine = coin
bas-gauche de la carte, Z0 = surface du cuivre.
usage : python -I mach3.py [profondeur_mm]   (defaut 0.10)
"""
import sys, os, math, runpy, io, contextlib
from shapely.geometry import Polygon, LineString, Point, box
from shapely.geometry.polygon import orient
from shapely import affinity
from shapely.ops import unary_union
HERE = os.path.dirname(os.path.abspath(__file__))
_argv = sys.argv; sys.argv = [sys.argv[0]]
with contextlib.redirect_stdout(io.StringIO()):
    G = runpy.run_path(os.path.join(HERE, 'fraisage.py'), run_name='fraisage')
sys.argv = _argv
copper, W, H, OUT = G['copper'], G['W'], G['H'], G['OUT']

TIP, ANG = 0.30, 30.0
DEPTH = float(sys.argv[1]) if len(sys.argv) > 1 else 0.10
DIA = TIP + 2 * DEPTH * math.tan(math.radians(ANG / 2))       # largeur de coupe a la profondeur
R = DIA / 2
FEED, PLUNGE, SAFE, RPM = 350, 150, 2.0, 18000
ZTC, DRILL_Z, DRILL_RPM = 20.0, -1.8, 12000   # Z changement d'outil, profondeur percage (FR4 1,6), vitesse forets

# vue cote cuivre, Y vers le haut : x' = W - x, y' = H - y  (rotation 180 deg = miroir + retournement Y)
cu = affinity.scale(copper, -1, -1, origin=(W / 2, H / 2))
# geometrie PROGRAMMEE = fermeture du cuivre par R : supprime les creux plus etroits que l'outil,
# son decalage de R par Mach3 donne exactement cuivre.buffer(R) -> pas d'erreur de gouge
prog = cu.buffer(R, 32).buffer(-R, 32)
prog = prog.simplify(0.002).buffer(0.006, 8, join_style=2)   # +6 um : la simplification ne mord jamais le cuivre

def rings_copper_right(g):
    """chaque contour oriente pour que le cuivre soit a DROITE du sens de marche -> G41 = outil hors cuivre"""
    for p in getattr(g, 'geoms', [g]):
        if p.geom_type != 'Polygon' or p.area < 1e-4: continue
        p = orient(p, sign=-1.0)          # exterieur horaire, trous anti-horaires
        yield list(p.exterior.coords)[:-1]
        for i in p.interiors: yield list(i.coords)[:-1]

def entry(ring):
    """point d'attaque au milieu du plus long segment ; amorce perpendiculaire cote hors cuivre (gauche)"""
    n = len(ring)
    for k in sorted(range(n), key=lambda i: -math.dist(ring[i], ring[(i + 1) % n])):
        a, b = ring[k], ring[(k + 1) % n]
        m = ((a[0] + b[0]) / 2, (a[1] + b[1]) / 2); L = math.dist(a, b)
        nx, ny = -(b[1] - a[1]) / L, (b[0] - a[0]) / L        # normale gauche
        for s in (2.2, 1.6, 1.25):                              # amorce > rayon outil, exigee par Mach3
            lead = (m[0] + nx * s * R, m[1] + ny * s * R)
            if Point(lead).distance(cu) > R + 0.02 and LineString([lead, (m[0] + nx * R, m[1] + ny * R)]).buffer(R * 0.95).intersection(cu).area < 1e-6:
                return m, lead, ring[k + 1:] + ring[:k + 1]
    raise RuntimeError('pas d amorce possible')

f = lambda v: f'{v:.4f}'.rstrip('0').rstrip('.')
g = [f'(AstrOlivier Focuser V4 - isolation par contournage G41 - Mach3)',
     f'(Vue COTE CUIVRE, origine X0 Y0 = coin BAS-GAUCHE de la carte 94 x 60, Z0 = surface du cuivre)',
     f'(Outil T1 : javelot 30 deg pointe 0.3 mm. A {DEPTH:.2f} mm de profondeur la coupe fait {DIA:.3f} mm)',
     f'(=> TABLE D OUTILS MACH3 : T1 Diametre = {DIA:.3f}   (Config > Tool Table))',
     f'(Autre profondeur : diametre = 0.3 + 2 x prof x 0.268 ; demander la regeneration du fichier)',
     f'(Puis evidement zone antenne WiFi/BT et languettes entre pistes, puis percages T2..T{1 + len(G["tools"])} : changement d outil a Z{ZTC:.0f})',
     '%',
     'G21 G90 G17 G40 G49 G80 G94 G64',
     f'G0 Z{ZTC:.0f}', '(T1 javelot 30 deg pointe 0.3)', 'T1 M6',
     f'S{RPM} M3', 'G4 P3', f'G0 Z{SAFE:.1f}']
n = 0; plen = 0; nsmall = [0]
def nn(items, key):
    out = []; pos = (0.0, 0.0); items = list(items)
    while items:
        j = min(range(len(items)), key=lambda i: math.dist(pos, key(items[i])))
        it = items.pop(j); out.append(it); pos = key(it)
    return out
_rings = [r for r in rings_copper_right(prog)]
_rings = nn(_rings, lambda r: Polygon(r).representative_point().coords[0] if len(r) > 2 else r[0])
for ring in _rings:
    if LineString(ring + [ring[0]]).length < 4 * R: continue
    try:
        m, lead, seq = entry(ring)
    except RuntimeError:
        # petite ouverture (interieur de lettre) : chemin du CENTRE outil sans compensation
        c = Polygon(ring).buffer(-R, 16)
        for p in getattr(c, 'geoms', [c]):
            if p.is_empty or p.geom_type != 'Polygon': continue
            q = list(p.exterior.simplify(0.005).coords)
            n += 1; nsmall[0] += 1
            g += [f'(contour {n} : petite ouverture, sans compensation)', f'G40 G0 X{f(q[0][0])} Y{f(q[0][1])}', f'G1 Z{-DEPTH:.3f} F{PLUNGE}']
            g += [f'G1 X{f(x)} Y{f(y)} F{FEED}' if i == 0 else f'X{f(x)} Y{f(y)}' for i, (x, y) in enumerate(q[1:])]
            g += [f'G0 Z{SAFE:.1f}']; plen += p.exterior.length
        continue
    n += 1
    g += [f'(contour {n})', f'G0 X{f(lead[0])} Y{f(lead[1])}', f'G1 Z{-DEPTH:.3f} F{PLUNGE}',
          f'G41 D1 G1 X{f(m[0])} Y{f(m[1])} F{FEED}']
    g += [f'X{f(x)} Y{f(y)}' for x, y in seq]
    g += [f'X{f(m[0])} Y{f(m[1])}', f'G40 G1 X{f(lead[0])} Y{f(lead[1])}', f'G0 Z{SAFE:.1f}']
    plen += LineString(seq + [seq[0]]).length

# ---- evidement de la zone antenne WiFi/BT (sans cuivre) : passes concentriques du centre outil, G40
def pocket():
    zone = affinity.scale(unary_union(G['ZONES']), -1, -1, origin=(W / 2, H / 2))
    reg = zone.difference(cu.buffer(R + 0.01, 32))           # centre outil : jamais a moins de R du cuivre
    step = 0.48 * DIA; rings = []; k = 0
    while True:
        r = reg.buffer(-k * step, 16) if k else reg
        if r.is_empty: break
        for p in getattr(r, 'geoms', [r]):
            if p.area > 1e-4: rings += [list(q.simplify(0.002).coords) for q in [p.exterior] + list(p.interiors)]
        k += 1
    out = [f'(evidement zone antenne WiFi/BT et languettes entre pistes : {len(rings)} passes, pas {step:.2f} mm, T1, G40)']
    pos = None; total = 0
    for q in rings:
        st = min(range(len(q)), key=lambda i: math.dist(pos, q[i])) if pos else 0
        q = q[st:-1] + q[:st + 1]
        link = pos and reg.buffer(0.001).contains(LineString([pos, q[0]]))
        if link: out += [f'G1 X{f(q[0][0])} Y{f(q[0][1])} F{FEED}']        # liaison a fond, dans la zone deja videe
        else:
            if pos: out += [f'G0 Z{SAFE:.1f}']
            out += [f'G0 X{f(q[0][0])} Y{f(q[0][1])}', f'G1 Z{-DEPTH:.3f} F{PLUNGE}']
        out += [f'G1 X{f(x)} Y{f(y)} F{FEED}' if i == 0 else f'X{f(x)} Y{f(y)}' for i, (x, y) in enumerate(q[1:])]
        pos = q[-1]; total += LineString(q).length
    return out + [f'G0 Z{SAFE:.1f}'], reg, total

# ---- percages : un outil par diametre, changement a Z20
def drilling():
    out = []; nb = 0
    for t, d in enumerate(sorted(G['tools']), 2):
        pts = nn([G['MIR'](x, y) for x, y in G['tools'][d]], lambda p: p)
        out += [f'G0 Z{ZTC:.0f}', 'M5', f'(T{t} foret {d:.1f} mm : {len(pts)} trous)', f'T{t} M6', f'S{DRILL_RPM} M3', 'G4 P3',
                f'G0 Z{SAFE:.1f}']                                   # Z20 uniquement pour le changement, tout le reste a Z2
        for x, y in pts:
            out += [f'G0 X{f(x)} Y{f(y)}', f'G1 Z{DRILL_Z:.2f} F{PLUNGE}', f'G0 Z{SAFE:.1f}']
        nb += len(pts)
    return out, nb

# ---- intervalles etroits entre pistes a cote de l'ESP32 : quelques passes pour enlever la languette restante
def slivers():
    sides = affinity.scale(G['SIDES'], -1, -1, origin=(W / 2, H / 2))
    gaps = cu.buffer(1.0, 16).buffer(-1.0, 16).difference(cu).intersection(sides).difference(affinity.scale(G['REMIS'], -1, -1, origin=(W / 2, H / 2)))   # moins de 2 mm entre deux cuivres
    reg = gaps.difference(cu.buffer(0.85 * DIA, 16))         # le contournage a deja enleve 0 .. DIA
    out = []; total = 0; k = 0; pos = (0.0, 0.0); todo = []
    while True:
        r = reg.buffer(-k * 0.55 * DIA, 16) if k else reg
        if r.is_empty: break
        for p in getattr(r, 'geoms', [r]):
            if p.geom_type == 'Polygon' and p.area > 0.003:
                todo += [list(q.simplify(0.01).coords) for q in [p.exterior] + list(p.interiors)]
        k += 1
    todo = [q for q in todo if LineString(q).length > 1.0]
    for q in nn(todo, lambda q: q[0]):
        out += [f'G0 X{f(q[0][0])} Y{f(q[0][1])}', f'G1 Z{-DEPTH:.3f} F{PLUNGE}']
        out += [f'G1 X{f(x)} Y{f(y)} F{FEED}' if i == 0 else f'X{f(x)} Y{f(y)}' for i, (x, y) in enumerate(q[1:])]
        out += [f'G0 Z{SAFE:.1f}']; total += LineString(q).length
    print(f'intervalles entre pistes : {len(todo)} passes, {total/1000:.2f} m ~ {total/FEED:.1f} min')
    return [f'(languettes entre pistes a cote de l ESP32 : {len(todo)} passes, T1, G40)'] + out

POCKET, POCKET_REG, POCKET_LEN = pocket()
POCKET += slivers()
print(f'evidement antenne : {POCKET_LEN/1000:.2f} m ~ {POCKET_LEN/FEED:.1f} min')
DRILL, NDRILL = drilling()
END = [f'G0 Z{SAFE:.1f}', 'M5', 'G0 X0 Y0', 'M30', '%']
g += POCKET + DRILL + END
fn = os.path.join(OUT, f'5_MACH3_isolation_G41_javelot30-0.3_prof{DEPTH:.2f}.tap')
open(fn, 'w', newline='\r\n').write('\n'.join(g) + '\n')
print(f'{fn}\n{n} contours, {len(g)} lignes, {plen/1000:.2f} m a {FEED} mm/min ~ {plen/FEED:.0f} min, diametre table = {DIA:.3f}')

# ---- verification : decalage de R des contours programmes == zone que doit parcourir l'outil
path_center = prog.buffer(R, 32)
ref = cu.buffer(R, 32)
print('ecart trajectoire compensee / ideale (mm2) :', round(path_center.symmetric_difference(ref).area, 4))
# l'outil (disque R centre sur la trajectoire) ne mord jamais le cuivre
print('distance mini trajectoire-cuivre :', round(min(LineString(r + [r[0]]).distance(cu) for r in
      [list(p.exterior.coords) for p in getattr(path_center, 'geoms', [path_center])]), 4), '(doit etre ~R =', round(R, 4), ')')

# ---- variante SANS compensation (G40) : trajectoire du CENTRE de l'outil deja calculee
h = [l for l in g[:6] if l.startswith('(')]
h[0] = '(AstrOlivier Focuser V4 - isolation, trajectoire CENTRE OUTIL deja decalee, G40 - Mach3)'
h[3] = f'(Pas de compensation : diametre de coupe pris en compte = {DIA:.3f} mm, a utiliser si G41 pose probleme)'
c = ['%', 'G21 G90 G17 G40 G49 G80 G94 G64', f'G0 Z{ZTC:.0f}', '(T1 javelot 30 deg pointe 0.3)', 'T1 M6', f'S{RPM} M3', 'G4 P3', f'G0 Z{SAFE:.1f}']
center = cu.buffer(R, 32).intersection(G['board'].buffer(0))
_cr = [list(r.simplify(0.002).coords) for p in getattr(center, 'geoms', [center]) for r in [p.exterior] + list(p.interiors)]
for q in nn(_cr, lambda q: q[0]):
    if True:
        c += [f'G0 X{f(q[0][0])} Y{f(q[0][1])}', f'G1 Z{-DEPTH:.3f} F{PLUNGE}']
        c += [f'G1 X{f(x)} Y{f(y)} F{FEED}' if i == 0 else f'X{f(x)} Y{f(y)}' for i, (x, y) in enumerate(q[1:])]
        c += [f'G0 Z{SAFE:.1f}']
c += POCKET + DRILL + END
fn2 = os.path.join(OUT, f'5b_MACH3_isolation_SANS-compensation_centre-outil_prof{DEPTH:.2f}.tap')
open(fn2, 'w', newline='\r\n').write('\n'.join(h + c) + '\n')
print(fn2, len(c), 'lignes')
