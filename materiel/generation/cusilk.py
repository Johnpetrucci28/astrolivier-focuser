"""Serigraphie gravee dans le cuivre : uniquement dans le plan, miroir pour etre lisible cote cuivre"""
import math
from shapely.geometry import box, Point
from shapely.ops import unary_union
from shapely import affinity
from shapely.prepared import prep
import silk as S
def build(L,pads,pour):
    mir=lambda g:affinity.scale(g,-1,1,origin=((g.bounds[0]+g.bounds[2])/2,0))
    keep=unary_union([Point(q['x'],q['y']).buffer(q['d']/2+.8) for q in pads])
    free=pour.difference(keep); fp=prep(free); placed=[]; out=[]; fail=[]
    def put(g,x,y,maxd=5,m=.35):
        b=g.bounds; w,h=b[2]-b[0]+2*m,b[3]-b[1]+2*m; g=mir(g)
        c=sorted(((i*.2,j*.2) for i in range(-int(maxd*5),int(maxd*5)+1) for j in range(-int(maxd*5),int(maxd*5)+1)),key=lambda d:math.hypot(*d))
        for dx,dy in c:
            if math.hypot(dx,dy)>maxd: break
            bb=box(x+dx-w/2,y+dy-h/2,x+dx+w/2,y+dy+h/2)
            if fp.contains(bb) and not any(bb.intersects(p) for p in placed):
                placed.append(bb); b=g.bounds
                out.append(affinity.translate(g,x+dx-(b[0]+b[2])/2,y+dy-(b[1]+b[3])/2)); return True
        return False
    lg=S.logo(0,0); lg=affinity.scale(lg,.87,.87,origin=(0,0))
    lg=lg.buffer(.06)              # epaissit les traits fins pour le laser
    if not put(lg,65.8,26,8): fail.append('LOGO')
    def T(s,x,y,h=1.3,maxd=4):
        for k in (1,.85,.72):
            if put(S.text(s,0,0,h*k),x,y,maxd): return
        fail.append(s)
    T('ESP32',65.8,37,2.2,6); T('USB',60,57.2,1.5)
    T('CÔTÉ CUIVRE',14,9,1.5,6); T('A4988',33.4,28,1.6,6)
    T('MOTEUR',10,22.3,1.5); T('12V',13,42.5,1.6); T('JOYSTICK : GND 3V3 X Y SW',36,1.7,1.15,9); T('OLED',87,12.8,1.4,5); T('TEMP',87,41.5,1.4,5)
    T('7805',39.5,56.2,1.7); T('D1',17.4,56.6,1.4); T('C1',15,38.5,1.3); T('C2',35,48.6,1.2,3); T('C3',40.5,43.6,1.2,3); T('C4',48,43,1.2,3); T('R2',36,15.5,1.2,5); T('R1',79,53,1.2,5); T('STRAP',53,3,1.1,6)
    short={'3V3':'3V3','GND':'GND','JOYX':'X','JOYSW':'SW','SCL':'SCL','SDA':'SDA','DQ':'DQ','1A':'1A','1B':'1B','2A':'2A','2B':'2B'}
    for q in pads:
        r=q['ref'];
        if r=='J1': T(short[q['net']],q['x']-2.9,q['y'],1.1,1.0)
        if r=='P1': T('-' if q['net']=='GND' else '+',q['x']+(-3.4),q['y'],1.8,1.5)
        if r=='D1' and q['net']=='VM': T('K',q['x'],q['y']+3,1.2,2.5)
        if r in('C1','C4') and q['net'] in('VM','+5V'): T('+',q['x']-2.4,q['y']+.5,1.4,2.5)
        if r=='J5': T(short[q['net']],q['x']+4,q['y'],1.0,2)
        if r=='J3': T(short[q['net']],q['x']+4.6,q['y'],1.0,1.2)
        if r=='U2' and q['n'] in('1','_','16'): T({'1':'EN','_':'DIR','16':'VM'}[q['n']],q['x']+(-2.6 if q['n']!='16' else 2.6),q['y'],.95,1.5)
        if r=='U1' and q['n'] in('1','15','16','30'): T({'1':'EN','15':'VIN','16':'3V3','30':'23','4':'34','13':'13'}[q['n']],q['x']+(2.8 if q['x']<60 else -2.8),q['y'],1.0,1.5)
    print('reperes cuivre:',len(out),'non places:',fail)
    return unary_union(out)
