import json,os,shutil,zipfile,re,sys
HERE=os.path.dirname(os.path.abspath(__file__)); R=os.path.join(HERE,'..'); X=os.path.join(R,'xTool')
sys.path.insert(0,HERE); import silk as S
L=json.load(open(os.path.join(HERE,'layout.json'))); W,H=L['W'],L['H']
def svg(fn,b,w,h): open(os.path.join(X,fn),'w',encoding='utf8').write(f'<?xml version="1.0" encoding="UTF-8"?>\n<svg xmlns="http://www.w3.org/2000/svg" width="{w}mm" height="{h}mm" viewBox="0 0 {w} {h}">\n{b}\n</svg>\n')
holes=[(W-q['x'],q['y'],q['h']) for c in L['comps'] for q in c['pads']]+[(W-x,y,2*L['holeR']) for x,y in L['holes']]
col={.9:'#ff0000',1.0:'#00aa00',1.1:'#ff8800',1.4:'#aa00ff',3.2:'#00aaff'}
f='<rect x="0" y="0" width="%g" height="%g" fill="none" stroke="#0000ff" stroke-width="0.1"/>'%(W,H)
# tous les trous : disque plein de 0,5 mm, une seule couleur
svg('5_TROUS_0.5mm_MIROIR.svg',f+'\n'+'\n'.join(f'<circle cx="{x:.3f}" cy="{y:.3f}" r="0.25" fill="#ff0000" stroke="none"/>' for x,y,d in holes),W,H)
def P(g): return '<path fill="#000" fill-rule="evenodd" d="'+' '.join('M'+' L'.join(f'{x:.3f},{y:.3f}' for x,y in r.coords[:-1])+' Z' for p in getattr(g,'geoms',[g]) for r in [p.exterior]+list(p.interiors))+'"/>'
b='<rect x="0" y="0" width="60" height="40" fill="none" stroke="#000" stroke-width="0.1"/>'
for i in range(51): b+=f'<path stroke="#000" stroke-width="0.1" fill="none" d="M{5+i},5 v{4 if i%10==0 else 3 if i%5==0 else 2}"/>'
for i in range(31): b+=f'<path stroke="#000" stroke-width="0.1" fill="none" d="M5,{8+i-3} h{4 if i%10==0 else 3 if i%5==0 else 2}"/>'
for k,x in enumerate((20,45.4)): b+=''.join(f'<circle cx="{x}" cy="{14+2.54*i:.2f}" r="0.5" fill="none" stroke="#000" stroke-width="0.1"/>' for i in range(8))
b+=P(S.text('50 mm',32,11.4,1.6))+P(S.text('25,4 mm',32.7,22,1.8))+P(S.text('HAUT',32,36.5,1.8))
svg('00_MIRE_ECHELLE_60x40mm.svg',b,60,40)

# --- decoupe du tour
svg('6_DECOUPE_TOUR_trait.svg',f.replace('#0000ff','#ff0000'),W,H)
K=.5  # largeur du sillon, entierement HORS carte : la piece finie reste a 94 x 60
svg('6bis_DECOUPE_TOUR_sillon_0.5mm.svg',f'<path fill="#ff0000" fill-rule="evenodd" d="M0,0 H{W+2*K} V{H+2*K} H0 Z M{K},{K} V{H+K} H{W+K} V{K} Z"/>',W+2*K,H+2*K)
# --- eprouvette 24 x 16 : pistes 0,9 / isolement 0,64, pastilles, trous
e='<path fill="#000" fill-rule="evenodd" d="M0,0 H24 V16 H0 Z '+' '.join(f'M2,{2+i*1.54:.2f} V{2.9+i*1.54:.2f} H14 V{2+i*1.54:.2f} Z' for i in range(4))+' '+' '.join(f'M{3+2.54*i-.95:.2f},11.5 a.95,.95 0 1 0 1.9,0 a.95,.95 0 1 0 -1.9,0 Z' for i in range(4))+'"/>'
e+=''.join(f'<circle cx="{18+ (i%2)*3}" cy="{3.5+(i//2)*4}" r="0.25" fill="#ff0000"/>' for i,d in enumerate((.9,1.0,1.1,1.4,1.0,1.0)))
svg('01_EPROUVETTE_24x16mm.svg',e,24,16)
# --- bitmap 1 bit, 1016 dpi = 40 px/mm exactement
import fitz
from PIL import Image
D=fitz.open(os.path.join(X,'1_CUIVRE_MIROIR_a-graver.svg')); pg=D[0]
pm=pg.get_pixmap(matrix=fitz.Matrix(3760/pg.rect.width,2400/pg.rect.height),colorspace=fitz.csGRAY,alpha=False)
im=Image.frombytes('L',(pm.width,pm.height),pm.samples).crop((0,0,3760,2400)).point(lambda v:255 if v>127 else 0).convert('1')
assert (pm.width,pm.height)==(3760,2400),(pm.width,pm.height)
im.save(os.path.join(X,'1ter_CUIVRE_MIROIR_bitmap_1016dpi.png'),dpi=(1016,1016))
print('bitmap',im.size,[round(v/40,2) for v in im.size],'mm')
open(os.path.join(X,'LISEZMOI.txt'),'w',encoding='utf-8-sig').write("""ASTROLIVIER FOCUSER - xTool F2 ULTRA MOPA (1064 nm)      Carte finie : 94,00 x 60,00 mm

TOUS LES FICHIERS CUIVRE / TROUS SONT DEJA EN MIROIR : NE PAS RE-INVERSER. "COTE CUIVRE" doit se lire a l'endroit.
Plaque simple face, environ 110 x 75 mm mini, cuivre vers le haut, degraissee.

1. ECHELLE  (00_MIRE_ECHELLE)
   Dans xTool, tout selectionner : 60 x 40 mm. Graver sur carton, mesurer : 50,0 mm / 30,0 mm / 25,4 mm (+/- 0,1).
   Fichiers carte : W = 94, H = 60. Si autre valeur : verrouiller le ratio, taper W = 94.

2. EPROUVETTE  (01_EPROUVETTE, 24 x 16 mm) sur une chute du MEME PCB
   noir = cuivre, rouge = trous. Critere : multimetre sans continuite entre pistes, FR4 a peine bruni.

3. CUIVRE : source MOPA IR, autofocus. Points de depart publies (a ajuster sur l'eprouvette) :
     Aalto Fablab  : 200 ns, 48 kHz, 1000 dpi, 2 passes, bidirectionnel, dot duration 50 us, puissance 90 %
     Fab Academy   : 200 ns, 65 kHz,  500 dpi, 3 passes, bidirectionnel, dot duration 100 us
       nettoyage   : puissance 50 %, vitesse 10000, 4 passes sur toute la surface
   Cette methode travaille en BITMAP : 1ter_...1016dpi.png (verifier 94 x 60 mm).
   Alternative vectorielle : 1_CUIVRE_MIROIR_a-graver.svg en remplissage.
   Cuivre restant -> une passe de plus. FR4 noirci -> moins de puissance ou plus vite.

4. TROUS, sans bouger la plaque
   5_TROUS_0.5mm_MIROIR.svg : 87 disques pleins de 0,5 mm (83 pastilles + 4 fixations), une seule couleur.
   Cadre bleu 94 x 60 = calage, A NE PAS GRAVER.
   Reglage a trouver sur l'eprouvette (6 trous de 0,5 mm) : aucun reglage publie pour cette machine.
   Remplissage, forte puissance, series courtes avec refroidissement, descendre le focus avec la profondeur.
   Controle : lumiere visible a travers chaque trou. Brosser, alcool, pas de continuite par le charbon.
   Ensuite AGRANDIR au foret carbure, le trou de 0,5 sert de guide :
     0,9 : C2 C3 C4 | 1,0 : ESP32 A4988 connecteurs R1 R2 C1 strap | 1,1 : 7805
     1,4 : bornier 12V, diode | 3,2 : 4 fixations

5. DECOUPE DU TOUR, EN TOUT DERNIER
      6_DECOUPE_TOUR_trait.svg         94 x 60 mm, un seul trait ferme (scie, fraiseuse, ou trait repere)
      6bis_DECOUPE_TOUR_sillon_0.5mm   95 x 61 mm, sillon a remplir, hors carte : piece finie 94 x 60 (laser, FR4 epais)
   Calage : MEME CENTRE que la carte. Coin haut-gauche de 6bis = coin de la carte moins 0,5 mm en X et Y.
   Laisser un petit pont ou bloquer la piece. On peut aussi graver un sillon puis casser / limer.

6. CALAGE
   La camera n'est pas assez precise pour un PCB (Aalto). Tout faire dans un seul projet, meme origine,
   grouper les calques, plaque bridee. Ne jamais deplacer la plaque entre les etapes 3, 4B et 5.

SECURITE : FR4 + cuivre = fumees toxiques. Extraction active, capot ferme, jamais sans surveillance. Poncage sous masque.
""")
names=[n for n in sorted(os.listdir(X)) if not n.startswith(('3_','2_PER','0_TOUT','2_3_','5_TROUS_LASER','5bis'))]
z=os.path.join(R,'AstrOlivier_Focuser_xTool.zip')
with zipfile.ZipFile(z,'w',zipfile.ZIP_DEFLATED) as q:
    for n in names: q.write(os.path.join(X,n),n)
    q.write(os.path.join(R,'verif_papier_1-1.pdf'),'verif_papier_1-1.pdf')
# controles
for n in names:
    if n.endswith('.svg'): print(n,re.search(r'width="(\S+)" height="(\S+)" viewBox="([^"]+)"',open(os.path.join(X,n),encoding='utf8').read()).groups())
from collections import Counter
print(Counter(round(h[2],1) for h in holes)); print(zipfile.ZipFile(z).testzip(),os.path.getsize(z))
