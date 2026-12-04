"""Serigraphie vectorielle AstrOlivier Focuser (geometries pleines, mm, vue composants)"""
import math
from shapely.geometry import Point, LineString, Polygon, box
from shapely.ops import unary_union
from shapely import affinity
from matplotlib.textpath import TextPath
from matplotlib.font_manager import FontProperties
FB=FontProperties(fname=r'C:\Windows\Fonts\segoeuib.ttf'); FL=FontProperties(fname=r'C:\Windows\Fonts\segoeuib.ttf'); FT=FontProperties(fname=r'C:\Windows\Fonts\georgiaz.ttf')
def text(s,x,y,h,f=FB,width=None,anchor='m'):
    """h = hauteur d'une capitale"""
    cap=TextPath((0,0),'H',size=100,prop=f).get_extents().height; tp=TextPath((0,0),s,size=100,prop=f)
    g=Polygon()
    for p in tp.to_polygons():
        if len(p)>3: g=g.symmetric_difference(Polygon(p).buffer(0))
    k=h/cap; a=g.bounds
    if width: k=width/(a[2]-a[0])
    g=affinity.scale(g,k,-k,origin=(0,0)); a=g.bounds
    dx={'m':x-(a[0]+a[2])/2,'l':x-a[0],'r':x-a[2]}[anchor]
    return affinity.translate(g,dx,y+cap*k/2)
def line(pts,w=.2): return LineString(pts).buffer(w/2,8)
def rect(x0,y0,x1,y1,w=.2,r=0):
    g=box(x0,y0,x1,y1)
    if r: g=g.buffer(-r).buffer(r,16)
    return g.exterior.buffer(w/2,8)
def ring(x,y,r,w=.2): return Point(x,y).buffer(r,48).exterior.buffer(w/2)
def star(x,y,r,n=4,q=.22):
    return Polygon([(x+(r if i%2==0 else r*q)*math.sin(math.pi*i/n),y-(r if i%2==0 else r*q)*math.cos(math.pi*i/n)) for i in range(2*n)])
def logo(x0,y0):
    """bloc 23.5 x 18 mm, coin haut-gauche"""
    o=[]
    # arc de ciel etoile
    # lunette sur trepied
    def tube(a,b,w): return box(a,-w/2,b,w/2)
    t=unary_union([tube(-3.6,1.6,1.5),tube(1.9,3.5,2.1),tube(-4.6,-3.8,.9),tube(-5.2,-4.85,1.3)])
    t=t.union(box(-2.6,-1.35,0,-1.0)).union(box(-2.2,-1.1,-2,-.7)).union(box(-.6,-1.1,-.4,-.7))
    t=affinity.translate(affinity.rotate(t,-32,origin=(0,0)),x0+6.2,y0+4.6)
    o.append(t)
    px,py=x0+6.2,y0+5.5
    o+=[Point(px,py).buffer(.55),line([(px,py),(px-2.1,py+4.0)],.42),line([(px,py),(px+2.1,py+4.0)],.42),line([(px,py),(px,py+4.0)],.42)]
    # Saturne
    sx,sy=x0+17.6,y0+3.8; d=Point(sx,sy).buffer(1.75,32)
    ell=affinity.rotate(affinity.scale(Point(sx,sy).buffer(1,64),3.5,.95),-20)
    ine=affinity.rotate(affinity.scale(Point(sx,sy).buffer(1,64),2.75,.6),-20); rg=ell.difference(ine)
    ax=math.radians(-20); ux,uy=math.cos(ax),math.sin(ax); vx,vy=-uy,ux
    half=Polygon([(sx+8*ux,sy+8*uy),(sx-8*ux,sy-8*uy),(sx-8*ux-8*vx,sy-8*uy-8*vy),(sx+8*ux-8*vx,sy+8*uy-8*vy)])
    back=rg.intersection(half); front=rg.difference(half)
    o.append(d.difference(front.buffer(.22))); o.append(front); o.append(back.difference(d.buffer(.22)))
    for x,y,r in[(11.6,1.0,1.15),(13.2,5.6,.7),(2.0,2.2,.8),(22.3,7.4,.85),(10.2,8.2,.55),(21.6,.6,.6),(15.6,8.0,.5),(8.4,-.2,.45)]: o.append(star(x0+x,y0+y,r))
    for x,y in[(12.2,3.4),(3.6,6.2),(19.5,7.0),(1.0,5.4),(14.0,1.6)]: o.append(Point(x0+x,y0+y).buffer(.2))
    # titre
    o.append(text('AstrOlivier',x0+11.75,y0+12.3,3,FT,width=23.4))
    y=y0+16.6
    for i,ch in enumerate('FOCUSER'): o.append(text(ch,x0+5.45+i*2.1,y,1.55))
    o+=[line([(x0+.2,y),(x0+3.4,y)],.25),line([(x0+20.1,y),(x0+23.3,y)],.25),star(x0+3.6,y,.6),star(x0+19.9,y,.6)]
    return unary_union(o)
def build(L,pads):
    W,H=L['W'],L['H']; C={c['ref']:c for c in L['comps']}; o=[]
    o.append(rect(1.1,1.1,W-1.1,H-1.1,.35,3.0)); o.append(rect(1.75,1.75,W-1.75,H-1.75,.14,2.5))
    frame=unary_union(o).difference(unary_union([box(60.5,H-3,71,H)]+[Point(x,y).buffer(3.4) for x,y in L['holes']])); o=[frame]
    for x,y in L['holes']: o+=[ring(x,y,2.9,.25)]
    o.append(affinity.scale(logo(7.0,3.3),.9,.9,origin=(7.0,3.0)))
    P=lambda r,n: next(q for q in C[r]['pads'] if q['n']==str(n))
    # ESP32
    x0,y0,x1,y1=C['U1']['box']; o.append(rect(x0,y0,x1,y1,.25,1.5))
    o.append(rect(56.7,y0+.9,74.7,y0+26.5,.2)); m=[(57.7,y0+6.2)]
    for i in range(8):
        X=57.7+2.1*i; m+=[(X,y0+1.9),(X+1.05,y0+1.9),(X+1.05,y0+4.8),(X+2.1,y0+4.8)]
    o.append(line(m[:-1],.3)); o.append(rect(58.2,y0+7.4,73.2,y0+24.8,.2,.5))
    o.append(text('ESP32',65.7,y0+14,2.6)); o.append(text('WROOM · HW-394',65.7,y0+18,1.15,width=12.4))
    o.append(rect(61.2,52.6,70.2,y1+.8,.25,.6)); o.append(text('USB',65.7,55.8,1.5)); o.append(text('U1',65.7,39.5,1.4))
    lab={1:'EN',2:'VP',3:'VN',4:'34',5:'35',6:'32',7:'33',8:'25',9:'26',10:'27',11:'14',12:'12',13:'13',14:'GND',15:'VIN',16:'3V3',17:'GND',18:'15',19:'2',20:'4',21:'RX2',22:'TX2',23:'5',24:'18',25:'19',26:'21',27:'RX0',28:'TX0',29:'22',30:'23'}
    for q in C['U1']['pads']:
        n=int(q['n']); L_=n<=15
        o.append(text(lab[n],q['x']+(1.45 if L_ else -1.45),q['y'],.72,anchor='l' if L_ else 'r'))
    # A4988
    x0,y0,x1,y1=C['U2']['box']; o.append(rect(x0,y0,x1,y1,.25,.6)); o.append(text('A4988',33.35,23.3,1.1))
    o.append(rect(31.6,27,35.1,30.5,.2,.3)); o.append(ring(33.35,35.2,1.15,.2)); o.append(line([(32.5,35.2),(34.2,35.2)],.2))
    nm=['EN','MS1','MS2','MS3','RST','SLP','STEP','DIR','GND','VDD','1B','1A','2A','2B','GND','VMOT']
    for q in C['U2']['pads']:
        r=int(q['n'])<=8; o.append(text(nm[int(q['n'])-1],q['x']+(-1.35 if r else 1.35),q['y'],.75,anchor='r' if r else 'l'))
    # connecteurs
    def hdr(ref,title,tx,ty,names,side,h=.8):
        x0,y0,x1,y1=C[ref]['box']; o.append(rect(x0,y0,x1,y1,.25,.35)); o.append(text(title,tx,ty,1.15))
        for q,nm in zip(C[ref]['pads'],names):
            if side=='l': o.append(text(nm,x0-.5,q['y'],h,anchor='r'))
            elif side=='r': o.append(text(nm,x1+.5,q['y'],h,anchor='l'))
            elif side=='b': o.append(text(nm,q['x'],y1+.95,h*.82))
    hdr('J1','MOTEUR',10,23.4,['2B','2A','1A','1B'],'l')
    j=C['J2']; hdr('J2','JOYSTICK',41.1,6.3,[],'b')
    for q in j['pads']: o.append(text({'1':'GND','2':'3V3','3':'X','4':'Y','5':'SW'}[q['n']],q['x'],11.3,.7))
    hdr('J3','OLED',87,13.4,['GND','VCC','SCL','SDA'],'l'); hdr('J5','TEMP',87,42.5,['GND','DQ','3V3'],'l')
    # bornier
    x0,y0,x1,y1=C['P1']['box']; o.append(rect(x0,y0,x1,y1,.25,.4)); o.append(line([(x0+1.2,y0),(x0+1.2,y1)],.2)); o.append(text('12V',7.6,y0-1.3,1.4))
    o.append(line([(9.5,P('P1',1)['y']),(10.5,P('P1',1)['y'])],.25)); yy=P('P1',2)['y']; o+=[line([(9.5,yy),(10.5,yy)],.25),line([(10,yy-.5),(10,yy+.5)],.25)]
    # diode
    x0,y0,x1,y1=C['D1']['box']; y=55.2; o+=[rect(x0,y0,x1,y1,.25,.5),box(x1-1.7,y0,x1-.9,y1),line([(12.5,y),(x0,y)]),line([(x1,y),(22.3,y)]),text('D1',(x0+x1)/2-.6,y-1,1.2),text('1N5822',(x0+x1)/2-.8,y+1,.85)]
    # condensateurs chimiques
    for ref,v in(('C1','100µF'),('C4','100µF')):
        x,y,r=C[ref]['circ']; p,n=P(ref,1),P(ref,2); o.append(ring(x,y,r,.25)); s=1 if n['y']>y else -1
        seg=Point(x,y).buffer(r-.3,48).intersection(box(x-9,y+s*r*.72 if s>0 else y-9,x+9,y+9 if s>0 else y-r*.72)); o.append(seg)
        xx=x+r*.55; o+=[line([(xx-.45,p['y']),(xx+.45,p['y'])],.22),line([(xx,p['y']-.45),(xx,p['y']+.45)],.22)]
        o.append(text(ref,x-r*.6,y,1.0 if ref=='C1' else .8));
    o.append(text('100µF',20+5.2,43.6,.0001) if 0 else text('35V',20-2.2,40.9,.65))
    # condensateurs film
    x0,y0,x1,y1=C['C2']['box']; o+=[rect(x0,y0,x1,y1,.2,.6),text('C2',32.5,50.5,.95),text('330n',32.5,49.1,.65)]
    x0,y0,x1,y1=C['C3']['box']; o+=[rect(x0,y0,x1,y1,.2,.6),text('C3',40.54,45.5,.85),text('100n',40.54,46.7,.65)]
    # 7805
    x0,y0,x1,y1=C['U3']['box']; o+=[rect(x0,y0,x1,y1,.25),box(x0,y1-1.1,x1,y1),text('7805',40.54,56.3,1.3),text('U3',34.4,52.6,.9) if 0 else text('U3',36.3,56.3,1.0)]
    for n,t in((1,'IN'),(2,'GND'),(3,'OUT')): o.append(text(t,P('U3',n)['x'],49.7,.65))
    # resistances
    def res(ref,v,vert):
        x0,y0,x1,y1=C[ref]['box']; a,b=C[ref]['pads']; o.append(rect(x0,y0,x1,y1,.25,.6))
        if vert:
            o.append(line([(a['x'],a['y']),(a['x'],y1)])); o.append(line([(b['x'],b['y']),(b['x'],y0)]))
            o.append(affinity.rotate(text(f'{ref} {v}',(x0+x1)/2,(y0+y1)/2,.95),-90))
        else:
            o.append(line([(a['x'],a['y']),(x0,y0/2+y1/2)])); o.append(line([(b['x'],b['y']),(x1,y0/2+y1/2)])); o.append(text(f'{ref} {v}',(x0+x1)/2,(y0+y1)/2,.95))
    res('R1','4k7',0); res('R2','10k',1)
    a,b=C['ST1']['pads']; o+=[line([(a['x'],a['y']),(b['x'],b['y'])],.3),affinity.rotate(text('STRAP',51.1,5.8,.8),-90)]
    g=unary_union(o)
    return g.difference(unary_union([Point(q['x'],q['y']).buffer(q['d']/2+.25) if not q['sq'] else box(q['x']-q['d']/2-.25,q['y']-q['d']/2-.25,q['x']+q['d']/2+.25,q['y']+q['d']/2+.25) for q in pads])).intersection(box(0,0,W,H))
