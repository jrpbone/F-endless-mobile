/* Draws the ship: baked light with a main direction, so bumps and shine still react. */
const GL_COMMON=`
vec3 tone(vec3 c){c*=EXPO;c=(c*(2.51*c+.03))/(c*(2.43*c+.59)+.14);c=pow(clamp(c,0.,1.),vec3(1./2.2));return mix(vec3(dot(c,vec3(.3,.59,.11))),c,SAT);}
vec3 bump(vec3 p,vec3 N,vec2 uv,vec2 t){vec3 a=dFdx(p),b=dFdy(p);vec2 c=dFdx(uv),d=dFdy(uv);vec3 x=cross(b,N),y=cross(N,a);vec3 T=x*c.x+y*d.x,B=x*c.y+y*d.y;float m=inversesqrt(max(max(dot(T,T),dot(B,B)),1e-12));return normalize(T*m*t.x+B*m*t.y+N*sqrt(max(.05,1.-dot(t,t))));}
vec3 flashes(vec3 p,vec3 n){vec3 s=vec3(0.);for(int i=0;i<3;i++){vec3 d=flP[i].xyz-p;float r=dot(d,d);s+=flC[i]*max(0.,dot(n,d)*inversesqrt(r+.01)*.7+.3)/(1.+r*1.4);}return s;}
`;
const U={flP:{value:[0,1,2].map(()=>new THREE.Vector4(0,-99,0,0))},flC:{value:[0,1,2].map(()=>new THREE.Vector3())},EXPO:{value:1.15},SAT:{value:1},HOLE:{value:new THREE.Vector4(-99,-99,.62,1)},HH:{value:3},HN:{value:new THREE.Vector2(0,1)},CUT:{value:99},SC:{value:new THREE.Vector4(0,0,0,0)},FOG:{value:null},FB:{value:new THREE.Vector4(0,0,1,1)}};
const UD='uniform vec4 flP[3];uniform vec3 flC[3];uniform float EXPO,SAT,CUT;uniform vec4 SC;uniform sampler2D FOG;uniform vec4 FB;';
/* seen from above: walls end at CUT, and places nobody sees are dark */
const ABOVE='if(CUT<50.&&SC.z<.5){vec2 fo=texture2D(FOG,(vP.xz-FB.xy)*FB.zw).rg;float se=smoothstep(.2,.8,fo.r),be=smoothstep(.2,.8,fo.g);c=mix(vec3(dot(c,vec3(.3,.59,.11))),c,.25+.75*se)*(.1+.24*be*(1.-se)+1.45*se);}if(SC.x>0.){float lu=dot(c,vec3(.3,.59,.11)),dx=SC.y-vP.x;vec3 b=dx<0.?vec3(0.):(vec3(.012,.07,.17)*(.25+2.4*lu)+vec3(.06,.3,.6)*exp(-dx*.55)*(.2+lu));b+=vec3(.35,.8,1.)*exp(-abs(dx)*3.);c=mix(c,b,SC.x);}';
const loader=new THREE.TextureLoader();let texLeft=0,texAll=0,onTex=()=>{};
function tex(u,srgb,rep=true){texLeft++;texAll++;const done=()=>{texLeft--;onTex()};let t;if(PKF[u]){t=new THREE.Texture();createImageBitmap(new Blob([PKF[u]],{type:kind(PKF[u])}),{imageOrientation:'flipY',premultiplyAlpha:'none',colorSpaceConversion:'none'}).then(i=>{t.image=i;t.needsUpdate=true;done()},done)}else t=loader.load(u,done,undefined,done);if(rep)t.wrapS=t.wrapT=THREE.RepeatWrapping;t.anisotropy=rep?6:1;if(srgb)t.colorSpace=THREE.NoColorSpace;return t}
/* wall pictures are shared by all ships */
const wallTex=new Map(),wt=(u,c)=>{let t=wallTex.get(u);if(!t)wallTex.set(u,t=tex(u,c));return t};
const unzip=d=>new Response(new Blob([d]).stream().pipeThrough(new DecompressionStream('gzip'))).arrayBuffer();
const kind=d=>{const q=new Uint8Array(d,4,4);return q[0]===102&&q[1]===116&&q[2]===121&&q[3]===112?'image/avif':'image/jpeg'};
/* shapes are stored as the steps between points, byte by byte. this puts them back in place */
function unstep(b,off){for(const[k,c,w]of[['pos',3,4],['uv',2,4],['lm',2,2],['idx',1,4]]){const[o,n]=off[k],s=c*w,r=n/c,q=new Uint8Array(b.slice(o,o+n*w)),d=new Uint8Array(b,o,n*w);for(let k=0;k<s;k++)for(let i=0,a=k*r,t=k;i<r;i++,t+=s)d[t]=q[a+i];const V=w===4?new Uint32Array(b,o,n):new Uint16Array(b,o,n);for(let i=c;i<n;i++)V[i]+=V[i-c]}return true}
async function openPack(u){const b=await fetch(u).then(r=>{if(!r.ok)throw Error('ship file '+r.status);return r.arrayBuffer()}),n=new DataView(b).getUint32(0,true),L=JSON.parse(new TextDecoder().decode(new Uint8Array(b,4,n))),Z={};await Promise.all(Object.keys(L).map(async e=>{const d=b.slice(4+n+L[e][0],4+n+L[e][0]+L[e][1]);Z[e]=L[e][2]?await unzip(d):d}));const pk=e=>Z[e]||null;pk.st=!!(L['.bin']&&L['.bin'][3]);return pk}
function packTex(d){texLeft++;texAll++;const t=new THREE.Texture(),done=()=>{texLeft--;onTex()};createImageBitmap(new Blob([d],{type:kind(d)}),{premultiplyAlpha:'none',colorSpaceConversion:'none'}).then(i=>{t.image=i;t.needsUpdate=true;done()},done);t.anisotropy=1;return t}
async function loadWorld(name,base='out/'){
 const T=THREE,pk=await openPack(base+'ship_'+name+'.bin'),js=e=>JSON.parse(new TextDecoder().decode(pk(e))),j=js('.json'),b=pk('.bin'),un=pk.st&&unstep(b,j.off),pr=pk('_probes.bin'),/* what stays whole when the ship is seen from above, and lids for cut columns */cw=js('_cut.json');
 const g=(k,C)=>new C(b,j.off[k][0],j.off[k][1]),lm=packTex(pk('_lm.jpg')),ld=packTex(pk('_ld.jpg'));lm.flipY=ld.flipY=false;lm.generateMipmaps=ld.generateMipmaps=false;lm.minFilter=ld.minFilter=T.LinearFilter;
 const at={position:new T.BufferAttribute(g('pos',Float32Array),3),normal:new T.BufferAttribute(g('nor',Float32Array),3),uv:new T.BufferAttribute(g('uv',Float32Array),2),lm:new T.BufferAttribute(g('lm',Uint16Array),2,true),tint:new T.BufferAttribute(g('tint',Uint8Array),3,true)},idx=g('idx',Uint32Array),wk=new Uint8Array(at.position.count);for(const[a,z]of cw.whole)wk.fill(255,a,z);at.wk=new T.BufferAttribute(wk,1,true);
 const mats={},vs='attribute vec2 lm;attribute vec3 tint;attribute float wk;varying float vK;varying vec2 vU,vL;varying vec3 vP,vN,vT;void main(){vK=wk;vU=uv;vL=lm;vP=position;vN=normal;vT=tint*1.594;gl_Position=projectionMatrix*viewMatrix*vec4(position,1.);}';
 const fs=UD+GL_COMMON.replace('EXPO)','EXPO)')+`uniform vec4 HOLE;uniform float HH;uniform vec2 HN;uniform sampler2D map,nm,gm,lmc,lmd;uniform float hasG;varying float vK;varying vec2 vU,vL;varying vec3 vP,vN,vT;
 void main(){if(vP.y>CUT&&vK<.5)discard;if(HOLE.w>2.5){vec2 q=vP.xz-HOLE.xy;float u=dot(q,HN);if(u>-.55&&u<1.6){vec2 b=abs(vec2(dot(q,vec2(HN.y,-HN.x)),vP.y-HH))-vec2(HOLE.z-.2,.73);if(length(max(b,0.))+min(max(b.x,b.y),0.)<.2)discard;}}else if(HOLE.w>1.5){vec2 q=vP.xz-HOLE.xy;float l=length(q);if(vP.y>HH&&l<HOLE.z*1.12){float a=atan(q.x,q.y);if(l<HOLE.z*(1.+.045*sin(a*5.+1.)+.03*sin(a*11.+2.)+.02*sin(a*23.)))discard;}}else if(vP.y<.12&&abs(vP.x-HOLE.x)<HOLE.z&&abs(vP.z-HOLE.y)<HOLE.z)discard;vec3 al=pow(texture2D(map,vU).rgb,vec3(2.2))*1.5*vT;vec3 t=texture2D(nm,vU).rgb;vec3 N=normalize(vN),n=bump(vP,N,vU,(t.xy*2.-1.)*vec2(1.,1.));
 vec3 L=texture2D(lmc,vL).rgb;L=L*L*6.;vec3 d=texture2D(lmd,vL).rgb*2.-1.;float f=clamp(length(d),0.,1.);d=normalize(d+N*.02);float b=max(dot(N,d),.18);float k=mix(1.,clamp(dot(n,d)/b,0.,2.2),.85*f);
 vec3 V=normalize(cameraPosition-vP),h=normalize(V+d);float s=pow(max(dot(n,h),0.),mix(10.,40.,t.b))*t.b*2.2*f;vec3 h2=reflect(-V,n);float fr=pow(1.-max(dot(n,V),0.),4.);
 vec3 c=al*(L*k+flashes(vP,n)*1.)+L*(s+fr*t.b*.35)*(al+.04)*1.6;
 if(hasG>.5)c+=pow(texture2D(gm,vU).rgb,vec3(2.2))*hasG*2.4;
 ${ABOVE.replace('float se=','if(vK>.5&&N.y>-.5)c=max(c,al*(.10+.16*max(N.y,0.)));if(vK>.5&&vP.y>.3)for(int i=0;i<8;i++){float a=float(i)*.785;fo=max(fo,texture2D(FOG,(vP.xz+vec2(cos(a),sin(a))*(i-i/2*2==0?1.4:2.8)-FB.xy)*FB.zw).rg);}float se=')} float z=CUT<50.?0.:length(cameraPosition-vP);c=mix(c,vec3(.012,.014,.017),1.-exp(-z*.012));gl_FragColor=vec4(tone(c),1.);}`;
 const root=new T.Group(),rooms=[];
 for(const[r,m,s,n]of j.parts){const f=j.mats[m];let M=mats[m];if(!M){const gl=j.glow.includes(f);M=mats[m]=new T.ShaderMaterial({uniforms:{...U,map:{value:wt(base+'t_'+f+'.jpg',1)},nm:{value:wt(base+'t_'+f+'_n.jpg')},gm:{value:gl?wt(base+'t_'+f+'_g.jpg',1):null},hasG:{value:gl?1:0},lmc:{value:lm},lmd:{value:ld}},vertexShader:vs,fragmentShader:fs})}
  const e=new T.BufferGeometry();for(const k in at)e.setAttribute(k,at[k]);const ix=idx.subarray(s,s+n);e.setIndex(new T.BufferAttribute(ix,1));const bb=new T.Box3(),q=new T.Vector3(),P=at.position.array;for(const i of ix)bb.expandByPoint(q.set(P[i*3],P[i*3+1],P[i*3+2]));e.boundingBox=bb;e.boundingSphere=bb.getBoundingSphere(new T.Sphere());
  const o=new T.Mesh(e,M);o.matrixAutoUpdate=false;(rooms[r]||(rooms[r]=new T.Group(),root.add(rooms[r]),rooms[r])).add(o)}
 const pb=new Uint8Array(pr),[px,pz,pw,ph]=j.probe;
 /* light at a point: six directions */
 const probe=(x,z,out)=>{out.fill(0);let W=0;const fx=x-px,fz=z-pz,ix=Math.floor(fx),iz=Math.floor(fz);for(let a=0;a<2;a++)for(let c=0;c<2;c++){const X=ix+a,Z=iz+c;if(X<0||Z<0||X>=pw||Z>=ph)continue;const i=j.pid[Z*pw+X];if(i<0)continue;const w=(a?fx-ix:1-fx+ix)*(c?fz-iz:1-fz+iz)+.001;W+=w;for(let k=0;k<18;k++){const v=pb[i*18+k]/255;out[k]+=v*v*6*w}}if(W)for(let k=0;k<18;k++)out[k]/=W;else out.fill(.12);return out};
 {/* only seen from above: lids on cut columns, a rim on the far walls, and a low edge where the wall on your side is left out */const p=[],q=[],sh=[],v=(x,y,z,f,c)=>{p.push(x,y,z);q.push(f[0],f[1]);sh.push(c)},quad=(a,b,c,d,f,k)=>{for(const t of[a,b,c,a,c,d])v(...t,f,k)};
  for(const h of cw.caps)for(let i=6;i<h.length;i+=2)for(const k of[2,i-2,i])if(i>4&&k<h.length-1)v(h[k],2.292,h[k+1],h,.016);
  for(const R of j.rooms){if(!R.segs)continue;const m=R.P.reduce((a,b)=>[a[0]+b[0]/R.P.length,a[1]+b[1]/R.P.length],[0,0]);for(const[x0,z0,x1,z1,gaps]of R.segs){const L=Math.hypot(x1-x0,z1-z0),ux=(x1-x0)/L,uz=(z1-z0)/L;let nx=-uz,nz=ux;if((m[0]-x0)*nx+(m[1]-z0)*nz<0){nx=-nx;nz=-nz}const far=nz>.3,W=.24,Y=far?2.292:.34;let at=0;
   for(const[g0,g1]of[...(far?[]:gaps),[L,L]]){const a=at-(at?0:.1),b=g0+(g0===L?.1:0);at=g1;if(b-a<.1)continue;for(let s=a;s<b-1e-6;s+=2){const e=Math.min(b,s+2),P=(t,o,y)=>[x0+ux*t-nx*o,y,z0+uz*t-nz*o],c=Math.max(.3,Math.min(L-.3,(s+e)/2)),f=[x0+ux*c+nx*.8,z0+uz*c+nz*.8];quad(P(s,0,Y),P(e,0,Y),P(e,W,Y),P(s,W,Y),f,far?.05:.075);if(!far){quad(P(s,W,Y),P(e,W,Y),P(e,W,0),P(s,W,0),f,.03);quad(P(s,0,Y),P(e,0,Y),P(e,0,0),P(s,0,0),f,.04)}}}}}
  const e=new T.BufferGeometry();e.setAttribute('position',new T.Float32BufferAttribute(p,3));e.setAttribute('fp',new T.Float32BufferAttribute(q,2));e.setAttribute('sh',new T.Float32BufferAttribute(sh,1));const o=new T.Mesh(e,new T.ShaderMaterial({uniforms:U,side:T.DoubleSide,vertexShader:'uniform float CUT;attribute vec2 fp;attribute float sh;varying vec3 vP;varying float vS;void main(){vP=vec3(fp.x,position.y,fp.y);vS=sh;gl_Position=CUT<50.?projectionMatrix*viewMatrix*vec4(position,1.):vec4(2.,2.,2.,1.);}',fragmentShader:UD+GL_COMMON+`varying vec3 vP;varying float vS;void main(){vec3 c=vec3(.92,1.,1.12)*vS;${ABOVE}gl_FragColor=vec4(tone(c),1.);}`}));o.frustumCulled=false;o.matrixAutoUpdate=false;root.add(o)}
 return{say:pk('_say.json')&&{l:js('_say.json'),d:pk('_say.mp3')},j,root,rooms,mats,probe,lm,ld}}
/* People, guns, doors: lit by the light around them. */
function litMat(o){const T=THREE,def=o.skin?{USE_SKINNING:''}:{};
 return new T.ShaderMaterial({defines:def,side:o.side||T.FrontSide,uniforms:{...U,map:{value:o.map},nm:{value:o.nm||null},gl:{value:o.gl||null},tint:{value:new T.Color(...(o.tint||[1,1,1]))},shirt:{value:o.shirt||null},shc:{value:new T.Color(...(o.shc||[0,0,0]))},glc:{value:new T.Color(...(o.glc||[1,1,1]))},pr:{value:o.pr||Array.from({length:6},()=>new T.Vector3(.3,.3,.3))},has:{value:new T.Vector3(o.nm?1:0,o.gl?1:0,o.shirt?1:0)},amb:{value:o.amb||0}},
 vertexShader:`#include <common>
 #include <skinning_pars_vertex>
 varying vec2 vU;varying vec3 vP,vN;void main(){vU=uv;vec3 objectNormal=normal;
 #include <skinbase_vertex>
 #include <skinnormal_vertex>
 #include <begin_vertex>
 #include <skinning_vertex>
 vec4 w=modelMatrix*vec4(transformed,1.);vP=w.xyz;vN=normalize(mat3(modelMatrix)*objectNormal);gl_Position=projectionMatrix*viewMatrix*w;}`,
 fragmentShader:UD+GL_COMMON+`uniform sampler2D map,nm,gl,shirt;uniform vec3 tint,shc,glc,has,pr[6];uniform float amb;varying vec2 vU;varying vec3 vP,vN;
 vec3 amb6(vec3 n){vec3 q=n*n;return q.x*(n.x>0.?pr[0]:pr[1])+q.y*(n.y>0.?pr[2]:pr[3])+q.z*(n.z>0.?pr[4]:pr[5]);}
 void main(){if(vP.y>CUT)discard;vec4 m=texture2D(map,vU);vec3 al=pow(m.rgb,vec3(2.2))*tint;if(has.z>.5)al+=pow(texture2D(shirt,vU).r,1.5)*shc;vec3 N=normalize(vN)*(gl_FrontFacing?1.:-1.),n=N;float g=.25;if(has.x>.5){vec3 t=texture2D(nm,vU).rgb;n=bump(vP,N,vU,(t.xy*2.-1.)*vec2(1.,1.));g=t.b;}
 vec3 V=normalize(cameraPosition-vP),r=reflect(-V,n);float fr=pow(1.-max(dot(n,V),0.),3.);vec3 a=amb6(n);vec3 c=al*(a*1.25+amb+flashes(vP,n)*1.);vec3 s=amb6(r);c+=s*s*(g*.55+fr*.35)*(al+.05);
 if(has.y>.5)c+=pow(texture2D(gl,vU).rgb,vec3(2.2))*glc;${ABOVE}float z=CUT<50.?0.:length(cameraPosition-vP);c=mix(c,vec3(.012,.014,.017),1.-exp(-z*.012));gl_FragColor=vec4(tone(c),m.a);}`})}
