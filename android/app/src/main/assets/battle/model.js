/* Loads the converted soldiers and guns. Units: Quake units, z up, x forward -> metres, y up, -z forward. */
const QU=1/38.5;
const TY={f:Float32Array,h:Int16Array,H:Uint16Array,B:Uint8Array,b:Int8Array,I:Uint32Array};
/* files that came in a pack */const PKF={};
async function loadParts(u){if(PKF[u+'.json']){const m=JSON.parse(new TextDecoder().decode(PKF[u+'.json'])),b=PKF[u+'.bin'];return[m,a=>a&&new TY[a[2]](b,a[0],a[1])]}const[m,b]=await Promise.all([fetch(u+'.json').then(r=>r.json()),fetch(u+'.bin').then(r=>r.arrayBuffer())]);return[m,a=>a&&new TY[a[2]](b,a[0],a[1])]}
async function loadChar(u){const[m,g]=await loadParts(u),T=THREE,geo=new T.BufferGeometry();
 geo.setAttribute('position',new T.BufferAttribute(g(m.pos),3));geo.setAttribute('normal',new T.BufferAttribute(g(m.nor),3));geo.setAttribute('uv',new T.BufferAttribute(g(m.uv),2));if(m.tan)geo.setAttribute('tangent',new T.BufferAttribute(g(m.tan),4));
 geo.setAttribute('skinIndex',new T.Uint16BufferAttribute(Array.from(g(m.bi)),4));geo.setAttribute('skinWeight',new T.BufferAttribute(Float32Array.from(g(m.bw),x=>x/255),4));
 const tri=g(m.tri).slice();for(let i=0;i<tri.length;i+=3){const t=tri[i];tri[i]=tri[i+2];tri[i+2]=t}geo.setIndex(new T.BufferAttribute(tri,1));m.groups.forEach((k,i)=>geo.addGroup(k[1],k[2],i));
 m.geo=geo;m.q=g(m.rot);m.p=g(m.mpos);m.mvAt={};m.moving.forEach((j,i)=>m.mvAt[j]=i);return m}
function makeChar(m,mats){const T=THREE,bones=m.joints.map(j=>{const b=new T.Bone();b.name=j[0];b.position.set(j[2],j[3],j[4]);b.quaternion.set(j[5],j[6],j[7],j[8]);return b});m.joints.forEach((j,i)=>j[1]>=0&&bones[j[1]].add(bones[i]));
 const mesh=new T.SkinnedMesh(m.geo,mats),root=new T.Group(),fix=new T.Group();fix.add(mesh);mesh.add(bones[0]);fix.rotation.set(-Math.PI/2,0,Math.PI/2);fix.scale.setScalar(QU);root.add(fix);mesh.updateMatrixWorld(true);mesh.bind(new T.Skeleton(bones));mesh.frustumCulled=false;
 const n=bones.length,qa=new T.Quaternion(),qb=new T.Quaternion();
 const at=(c,t)=>{const f=t*c.fps,k=c.loop?((f%c.n)+c.n)%c.n:Math.min(f,c.n-1),a=Math.floor(k),b=c.loop?(a+1)%c.n:Math.min(a+1,c.n-1);return[c.start+a,c.start+b,k-a]};
 const rd=(q,f,j)=>{const o=(f*n+j)*4;return q.set(m.q[o]/32767,m.q[o+1]/32767,m.q[o+2]/32767,m.q[o+3]/32767)};
 /* w: blend towards this clip. mask(j): only these joints */
 const pose=(name,t,w=1,mask)=>{const c=m.clips[name],[a,b,k]=at(c,t),M=m.moving.length;for(let j=0;j<n;j++){if(mask&&!mask[j])continue;rd(qa,a,j).slerp(rd(qb,b,j),k);if(w>=1)bones[j].quaternion.copy(qa);else bones[j].quaternion.slerp(qa,w);
  const i=m.mvAt[j];let x,y,z;if(i===undefined)[x,y,z]=m.still[j];else{const o=(a*M+i)*3,p=(b*M+i)*3;x=m.p[o]+(m.p[p]-m.p[o])*k;y=m.p[o+1]+(m.p[p+1]-m.p[o+1])*k;z=m.p[o+2]+(m.p[p+2]-m.p[o+2])*k}const B=bones[j].position;if(w>=1)B.set(x,y,z);else{B.x+=(x-B.x)*w;B.y+=(y-B.y)*w;B.z+=(z-B.z)*w}}};
 return{root,mesh,bones,pose,bone:s=>bones.find(b=>b.name===s)}}
async function loadGun(u,mat){const[m,g]=await loadParts(u),T=THREE,o=new T.Group();for(const s of m){const e=new T.BufferGeometry();e.setAttribute('position',new T.BufferAttribute(g(s.pos),3));e.setAttribute('normal',new T.BufferAttribute(g(s.nor),3));e.setAttribute('uv',new T.BufferAttribute(g(s.uv),2));const t=g(s.tri).slice();for(let i=0;i<t.length;i+=3){const x=t[i];t[i]=t[i+2];t[i+2]=x}e.setIndex(new T.BufferAttribute(t,1));const q=new T.Mesh(e,mat(s.mat));q.name=s.mat;o.add(q)}return o}
/* ---------------- people: a skeleton with movements, a head and an outfit, joined into one mesh ---------------- */
async function loadRig(u){const[m,g]=await loadParts(u);m.q=g(m.rot);m.p=g(m.mpos);m.mvAt={};m.moving.forEach((j,i)=>m.mvAt[j]=i);return m}
async function loadPiece(u){const[m,g]=await loadParts(u),q=g(m.pos),p=new Float32Array(m.n*3);for(let i=0;i<m.n;i++)for(let k=0;k<3;k++)p[i*3+k]=q[i*4+k]*m.sc[k]+m.lo[k];m.P=p;m.N=g(m.nor);m.U=g(m.uv);m.I=g(m.bi);m.W=g(m.bw);m.T={};for(const k in m.parts)m.T[k]=m.parts[k].map(g);return m}
/* list: [piece, [part names]] ; lod 0 near, 1 far. Each piece is one group with its own picture */
function joinPieces(list,lod){const T=THREE,use=[],idx=[],groups=[];let n=0;for(const[m,parts]of list){const map=new Int32Array(m.n).fill(-1),st=idx.length;for(const k of parts){const t=m.T[k]&&m.T[k][Math.min(lod,m.T[k].length-1)];if(!t)continue;for(const v of t){if(map[v]<0){map[v]=n++;use.push([m,v])}idx.push(map[v])}}groups.push([st,idx.length-st])}
 const p=new Float32Array(n*3),no=new Int8Array(n*4),u=new Uint16Array(n*2),bi=new Uint16Array(n*4),bw=new Uint8Array(n*4);use.forEach(([m,v],i)=>{for(let k=0;k<3;k++){p[i*3+k]=m.P[v*3+k];no[i*4+k]=m.N[v*4+k]}for(let k=0;k<2;k++)u[i*2+k]=m.U[v*2+k];for(let k=0;k<4;k++){bi[i*4+k]=m.I[v*4+k];bw[i*4+k]=m.W[v*4+k]}});
 const g=new T.BufferGeometry();g.setAttribute('position',new T.BufferAttribute(p,3));const nb=new T.InterleavedBuffer(no,4);g.setAttribute('normal',new T.InterleavedBufferAttribute(nb,3,0,true));g.setAttribute('uv',new T.BufferAttribute(u,2,true));g.setAttribute('skinIndex',new T.BufferAttribute(bi,4));g.setAttribute('skinWeight',new T.BufferAttribute(bw,4,true));g.setIndex(new T.BufferAttribute(n<65536?new Uint16Array(idx):new Uint32Array(idx),1));groups.forEach((k,i)=>k[1]&&g.addGroup(k[0],k[1],i));return g}
function makeKind(rig,list){const geo=joinPieces(list,0),far=joinPieces(list,1);return{...rig,geo,far,list,groups:list.map((l,i)=>[l[0].name||i])}}
