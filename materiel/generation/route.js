// Placement + routeur simple face (PathFinder). mm, y vers le bas, vue COTE COMPOSANTS
const fs=require('fs');const W=94,H=60,G=0.25,CLR=0.65,EDGE=0.8;
const C=[];function comp(ref,val,pads,x){C.push(Object.assign({ref,val,pads},x))}
const p=(n,x,y,net,d=1.9,h=1.0,sq=0)=>({n:String(n),x:+x.toFixed(3),y:+y.toFixed(3),net,d,h,sq:sq?1:0});
const ex={4:'JOYX',5:'JOYSW',6:'DIR',7:'STEP',8:'MS3',9:'MS2',10:'MS1',11:'EN',13:'DQ',14:'GND',15:'+5V',16:'3V3',17:'GND',26:'SDA',29:'SCL'};
let a=[];for(let i=1;i<=15;i++)a.push(p(i,53,13+2.54*(i-1),ex[i]||''));
for(let i=16;i<=30;i++)a.push(p(i,78.4,48.56-2.54*(i-16),ex[i]||''));
comp('U1','ESP32-WROOM HW-394',a,{box:[51.476,6.9,79.924,58.47]});
a=[];['EN','MS1','MS2','MS3','3V3','3V3','STEP','DIR'].forEach((n,i)=>a.push(p(i+1,39.7,38.4-2.54*i,n,1.9,1,i==0)));
['GND','3V3','1B','1A','2A','2B','GND','VM'].forEach((n,i)=>a.push(p(i+9,27,20.62+2.54*i,n)));
comp('U2','A4988',a,{box:[25.73,19.3,40.97,39.7]});
comp('U3','L7805CV',[p(1,38,52,'VM',1.9,1.1,1),p(2,40.54,52,'GND',1.9,1.1),p(3,43.08,52,'+5V',1.9,1.1)],{box:[35.5,50.4,45.6,54.9]});
comp('C2','330nF',[p(1,32.5,52.5,'VM',1.9,.9),p(2,32.5,47.42,'GND',1.9,.9)],{box:[31.2,46.2,33.8,53.7]});
comp('C3','100nF',[p(1,43.08,46,'+5V',1.9,.9),p(2,38,46,'GND',1.9,.9)],{box:[36.8,44.7,44.3,47.3]});
comp('C4','100uF 16V',[p(1,48,49.4,'+5V',1.9,.9,1),p(2,48,45.9,'GND',1.9,.9)],{circ:[48,47.65,3.15]});
comp('P1','12V DC',[p(1,7,42.5,'GND',3,1.4),p(2,7,47.58,'VIN12',3,1.4,1)],{box:[3,39.9,11,50.2]});
comp('D1','1N5822',[p(1,11,55.2,'VIN12',2.8,1.4),p(2,23.7,55.2,'VM',2.8,1.4,1)],{box:[12.6,52.6,22.1,57.8]});
comp('C1','100uF 35V',[p(1,20,41,'VM',2.2,1,1),p(2,20,37.5,'GND',2.2,1)],{circ:[20,39.25,4]});
comp('J1','MOTEUR',[['2B',33.32],['2A',30.78],['1A',28.24],['1B',25.7]].map((q,i)=>p(i+1,10,q[1],q[0],1.9,1,i==0)),{box:[8.7,24.4,11.3,34.6]});
comp('J2','JOYSTICK KY-023',[['JOYSW',36],['',38.54],['JOYX',41.08],['3V3',43.62],['GND',46.16]].map((q,i)=>p(5-i,q[1],9,q[0],1.9,1,i==4)),{box:[34.7,7.7,47.5,10.3]});
comp('J3','OLED I2C',[['GND',16],['3V3',18.54],['SCL',21.08],['SDA',23.62]].map((q,i)=>p(i+1,87,q[1],q[0],1.9,1,i==0)),{box:[85.7,14.7,88.3,24.9]});
comp('J5','DS18B20',[p(1,87,45,'GND',1.9,1,1),p(2,87,47.54,'DQ'),p(3,87,50.08,'3V3')],{box:[85.7,43.7,88.3,51.4]});
comp('R1','4k7',[p(1,72.5,56.5,'3V3'),p(2,82.66,56.5,'DQ')],{box:[74.4,55.2,80.8,57.8]});
comp('R2','10k',[p(1,33,14,'JOYSW'),p(2,33,3.84,'3V3')],{box:[31.7,5.7,34.3,12.1]});
comp('ST1','STRAP',[p(1,50,9,'GND'),p(2,50,2.6,'GND')],{line:1});
const HOLES=[[4,4],[90,4],[4,56],[90,56]],HR=1.6;
const PADS=[];C.forEach(c=>c.pads.forEach(q=>PADS.push({...q,ref:c.ref})));
const WID={VM:1.6,VIN12:1.6,'+5V':1.2,GND:1.0,'3V3':1.0,'1A':1.2,'1B':1.2,'2A':1.2,'2B':1.2};const w=n=>WID[n]||0.9;
const nx=Math.round(W/G)+1,ny=Math.round(H/G)+1,N=nx*ny;
function dist(x,y,q){if(!q.sq)return Math.hypot(x-q.x,y-q.y)-q.d/2;const dx=Math.abs(x-q.x)-q.d/2,dy=Math.abs(y-q.y)-q.d/2;return dx>0&&dy>0?Math.hypot(dx,dy):Math.max(dx,dy)}
const nets=[...new Set(PADS.map(q=>q.net).filter(Boolean))].filter(n=>PADS.filter(q=>q.net==n).length>1);
const block={};for(const n of nets){const b=new Uint8Array(N),hw=w(n)/2;for(let j=0;j<ny;j++)for(let i=0;i<nx;i++){const x=i*G,y=j*G;let k=0;
 if(x<EDGE+hw||y<EDGE+hw||x>W-EDGE-hw||y>H-EDGE-hw)k=1;
 for(const h of HOLES)if(Math.hypot(x-h[0],y-h[1])<HR+1.0+hw)k=1;
 if(!k)for(const q of PADS)if(q.net!=n&&Math.abs(x-q.x)<4&&Math.abs(y-q.y)<4&&dist(x,y,q)<CLR+hw-0.005){k=1;break}
 if(n=='3V3'&&x>54.6&&x<77&&y>7.5&&y<47)k=1;
 b[j*nx+i]=k}block[n]=b}
const hist=new Float32Array(N),use={};nets.forEach(n=>use[n]=new Set());
function disk(r){const o=[],k=Math.ceil(r/G);for(let j=-k;j<=k;j++)for(let i=-k;i<=k;i++)if(Math.hypot(i,j)*G<r-0.005)o.push([i,j]);return o}
function occ(n){const o=new Uint8Array(N);for(const m of nets){if(m==n)continue;const D=disk(w(n)/2+w(m)/2+CLR);for(const c of use[m]){const x=c%nx,y=(c-x)/nx;for(const[a,b]of D){const X=x+a,Y=y+b;if(X>=0&&Y>=0&&X<nx&&Y<ny)o[Y*nx+X]=1}}}return o}
const cell=q=>Math.round(q.y/G)*nx+Math.round(q.x/G);
class Heap{constructor(){this.k=[];this.v=[]}
push(k,v){let i=this.k.length;this.k.push(k);this.v.push(v);while(i){const p=(i-1)>>1;if(this.k[p]<=k)break;this.k[i]=this.k[p];this.v[i]=this.v[p];i=p}this.k[i]=k;this.v[i]=v}
pop(){const r=[this.k[0],this.v[0]],k=this.k.pop(),v=this.v.pop(),n=this.k.length;if(n){let i=0;for(;;){let c=2*i+1;if(c>=n)break;if(c+1<n&&this.k[c+1]<this.k[c])c++;if(this.k[c]>=k)break;this.k[i]=this.k[c];this.v[i]=this.v[c];i=c}this.k[i]=k;this.v[i]=v}return r}
get n(){return this.k.length}}
const DX=[1,1,0,-1,-1,-1,0,1],DY=[0,1,1,1,0,-1,-1,-1];let paths={};
function routeNet(n,pf){use[n]=new Set();paths[n]=[];const o=occ(n),b=block[n];const pads=PADS.filter(q=>q.net==n);
 const link={};C.forEach(c=>{if(c.ref.startsWith('ST')&&c.pads[0].net==n){link[cell(c.pads[0])]=cell(c.pads[1]);link[cell(c.pads[1])]=cell(c.pads[0])}});
 const tree=new Set();const left=new Set(pads.map(cell));let ok=true;
 const add=c=>{tree.add(c);left.delete(c);if(link[c]!==undefined&&!tree.has(link[c]))add(link[c])};add(cell(pads[0]));
 while(left.size){const d=new Float32Array(N*8).fill(1e9),from=new Int32Array(N*8).fill(-1),hp=new Heap();
  for(const c of tree)for(let k=0;k<8;k++){d[c*8+k]=0;hp.push(0,c*8+k)}
  let end=-1;while(hp.n){const[k,s]=hp.pop();if(k>d[s]+1e-4)continue;const c=s>>3,dir=s&7;if(left.has(c)){end=s;break}
   const x=c%nx,y=(c-x)/nx,start=tree.has(c);
   for(let q=0;q<8;q++){let t=Math.abs(q-dir);t=Math.min(t,8-t);if(!start&&t>2)continue;const X=x+DX[q],Y=y+DY[q];if(X<0||Y<0||X>=nx||Y>=ny)continue;const e=Y*nx+X;if(b[e])continue;
    const L=q%2?1.4142:1,nk=k+L*(1+hist[e])*(o[e]?1+pf:1)+(start?0:t*0.6);const ns=e*8+q;if(nk<d[ns]-1e-4){d[ns]=nk;from[ns]=s;hp.push(nk,ns)}}}
  if(end<0){ok=false;console.log('NO PATH',n,[...left].map(c=>[c%nx*G,Math.floor(c/nx)*G]));break}
  const path=[];let s=end;while(s>=0){path.push(s>>3);if(tree.has(s>>3)&&path.length>1)break;s=from[s]}
  paths[n].push(path);path.forEach(c=>{use[n].add(c)});path.forEach(add)}
 return ok}
let pf=0.5,done=false;nets.sort((a,b)=>PADS.filter(q=>q.net==a).length-PADS.filter(q=>q.net==b).length);
for(let it=0;it<60;it++){let ok=true;for(const n of nets)ok=routeNet(n,pf)&&ok;let bad=0,bn=[];for(const n of nets){const o=occ(n);let k=0;for(const c of use[n])if(o[c]){k++;hist[c]+=0.6}if(k){bad+=k;bn.push(n+':'+k)}}
 console.log(it,bad,bn.join(' '));if(!bad&&ok){done=true;break}pf=Math.min(pf*1.35,200)}
const tracks=[];for(const n in paths)for(const P of paths[n]){const pts=P.map(c=>[c%nx*G,Math.floor(c/nx)*G]);const at=q=>PADS.find(z=>z.net==n&&cell(z)==Math.round(q[1]/G)*nx+Math.round(q[0]/G));
 let out=[pts[0]];for(let i=1;i<pts.length-1;i++){const B=pts[i],D=pts[i+1],A=pts[i-1];if((B[0]-A[0])*(D[1]-B[1])-(B[1]-A[1])*(D[0]-B[0])!=0)out.push(B)}out.push(pts[pts.length-1]);
 const z0=at(out[0]),z1=at(out[out.length-1]);if(z0)out.unshift([z0.x,z0.y]);if(z1)out.push([z1.x,z1.y]);out=out.filter((q,i)=>!i||Math.hypot(q[0]-out[i-1][0],q[1]-out[i-1][1])>1e-6);tracks.push({net:n,w:w(n),pts:out})}
fs.writeFileSync('layout.json',JSON.stringify({W,H,comps:C,holes:HOLES,holeR:HR,tracks,done}));console.log('done',done);
