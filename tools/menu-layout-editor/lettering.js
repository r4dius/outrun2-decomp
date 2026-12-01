const $=id=>document.getElementById(id),clone=v=>structuredClone(v);
const catalog=await fetch('/api/lettering/catalog').then(r=>r.json());
const storageKey='outrun.menu-lettering.draft.'+catalog.baseline.base;
let recovered=null;try{recovered=JSON.parse(localStorage.getItem(storageKey));}catch{}
let draft=clone(recovered??catalog.saved??catalog.baseline);draft.positions??={};
let scene=catalog.scenes.find(s=>s.token===0x440045)??catalog.scenes[0],frame=scene.frame,contextId=null;
let selected=scene.labels[0],selectedElement=null,result=null,textures=new Map(),background=null;
let history=[],future=[],timer,revision=0,view='edited',drag=null,currentSnapshot=null;
const editedCache=new Map(),originalCache=new Map(),originalLoading=new Map(),imageCache=new Map();
const tintCache=new WeakMap();
const canvas=$('preview'),ctx=canvas.getContext('2d');
const activeContext=()=>catalog.contexts.find(c=>c.id===contextId);
const pose=()=>`${scene.token}@${contextId??frame}`;
const source=id=>catalog.labels[id];
const element=()=>result?.elements?.find(e=>e.id===selectedElement);
const visibleIds=()=>result?.elements?.length?[...new Set(result.elements.map(e=>e.label))]:scene.labels;
const names={text:'Text',x:'X · screen position',y:'Y · screen position',capHeight:'Text height',scaleX:'Text width scale',inkWidth:'Alignment area width',anchor:'Alignment',letterSpacing:'Letter spacing',wordSpacing:'Extra word spacing',lineStep:'Line spacing',color:'Color'};
function base(id){const l=source(id),widget=activeContext()?.widgets?.find(w=>w.key===l.key),e=id===selected?element():null;return {...l,...(widget?{text:widget.text}:{}),...(e?e.baseline:{})};}
function current(id){const l={...base(id),...draft.edits[source(id).key]};if(id===selected&&element())Object.assign(l,element().position);return l;}
function editedCount(){return Object.keys(draft.edits).length+Object.keys(draft.positions).length;}
function persist(){try{localStorage.setItem(storageKey,JSON.stringify(draft));}catch{}}
function checkpoint(){history.push(clone(draft));if(history.length>100)history.shift();future=[];}
function normalize(){for(const key of Object.keys(draft.edits))if(!Object.keys(draft.edits[key]).length)delete draft.edits[key];for(const key of Object.keys(draft.positions))if(!Object.keys(draft.positions[key]).length)delete draft.positions[key];}
function updateStatus(){const title=activeContext()?.title??'Isolated layer';$('status').textContent=`${result?.elements?.length??visibleIds().length} text elements · ${editedCount()} edited · ${view==='edited'?'New lettering':'Original artwork'} · ${title}`;}
function choose(id,ident=null){selected=id;selectedElement=ident??result?.elements?.find(e=>e.label===id)?.id??null;inspector();list();draw();}
function refresh(rebuild=true){$('undo').disabled=!history.length;$('redo').disabled=!future.length;$('edited').setAttribute('aria-pressed',view==='edited');$('retail').setAttribute('aria-pressed',view==='retail');if(rebuild)inspector();list();}
function applyPositions(){
 if(!result)return;
 for(const e of result.elements??[]){
  const l=source(e.label),old=draft.edits[l.key]??{},[ax,ay,bx,by]=e.basis;
  const lx=(old.x??l.x)-l.x,ly=(old.y??l.y)-l.y,p=draft.positions[e.id]??{};
  const wanted={x:p.x??e.baseline.x+ax*lx+bx*ly,y:p.y??e.baseline.y+ay*lx+by*ly};
  const dx=wanted.x-e.position.x,dy=wanted.y-e.position.y;
  for(const q of [...result.quads,...(result.hitQuads??[])])if(q.element===e.id){for(const v of q.vertices){v[0]+=dx;v[1]+=dy;}if(q.inkBounds)q.inkBounds=[q.inkBounds[0]+dx,q.inkBounds[1]+dy,q.inkBounds[2]+dx,q.inkBounds[3]+dy];}
  e.bounds=[e.bounds[0]+dx,e.bounds[1]+dy,e.bounds[2]+dx,e.bounds[3]+dy];e.position=wanted;
 }
}
function change(field,value){
 checkpoint();
 if(field==='x'||field==='y'){
  const e=element();if(!e)return;const position=draft.positions[e.id]??={};position[field]=value;
 }else{const b=base(selected),edit=draft.edits[b.key]??={};if(value===b[field])delete edit[field];else edit[field]=value;}
 normalize();persist();view='edited';
 if(field==='x'||field==='y'){applyPositions();refresh(false);draw();updateStatus();}else{refresh(false);schedule();}
}
function resetField(field){
 checkpoint();const key=source(selected).key;
 if(field==='x'||field==='y'){
  if(selectedElement&&draft.positions[selectedElement])delete draft.positions[selectedElement][field];
  if(draft.edits[key])delete draft.edits[key][field];
  normalize();persist();view='edited';applyPositions();refresh();draw();updateStatus();
 }else{if(draft.edits[key])delete draft.edits[key][field];normalize();persist();view='edited';refresh();schedule();}
}
function list(){
 const search=$('search').value.toLowerCase();$('labels').replaceChildren();
 const entries=$('all').checked?catalog.labels.map(l=>({label:l.id,id:null})):result?.elements?.length?result.elements:scene.labels.map(id=>({label:id,id:null}));
 for(const e of entries){const l=current(e.label),title=l.binding??l.text.replaceAll('\n',' / ');if(!`${title} ${l.text}`.toLowerCase().includes(search))continue;
  const button=document.createElement('button');button.textContent=title;button.className=(e.label===selected&&(!e.id||e.id===selectedElement)?'selected ':'')+(draft.edits[l.key]||(e.id&&draft.positions[e.id])?'edited':'');
  button.onclick=()=>{if(!visibleIds().includes(e.label)){const targets=catalog.scenes.filter(s=>s.labels.includes(e.label)||s.contexts.some(key=>catalog.contexts.find(c=>c.id===key).labels.includes(e.label)));targets.sort((a,b)=>Number(!!b.contexts.length)-Number(!!a.contexts.length));if(targets[0])setScene(targets[0].token);}choose(e.label,e.id);};$('labels').append(button);
 }
}
function inspector(){
 const l=current(selected),e=element();$('name').textContent=l.binding??l.text.replaceAll('\n',' / ');
 $('usage').textContent=e?'X = 0 is the left screen edge. Y = 0 is the top screen edge. Units: 640 × 480 game canvas.':'Select a visible text occurrence to edit its screen position.';
 $('fields').replaceChildren();
 for(const [key,name]of Object.entries(names)){
  const box=document.createElement('div');box.className='property';const label=document.createElement('label');label.textContent=key==='text'&&l.binding?'Captured sample text':name;label.htmlFor='field-'+key;const line=document.createElement('div');line.className='line';let input;
  if(key==='text'){input=document.createElement('textarea');input.value=l[key];}
  else if(key==='anchor'){input=document.createElement('select');['Left','Center','Right'].forEach((name,i)=>input.add(new Option(name,i)));input.value=l[key];}
  else{input=document.createElement('input');input.type=key==='color'?'color':'number';input.value=key==='color'?'#'+l[key].toString(16).padStart(6,'0'):Math.round(l[key]*1000)/1000;
   if(key!=='color'){[input.min,input.max]=(key==='x'||key==='y')?[-4096,4096]:catalog.limits[key];input.step=(key==='x'||key==='y')?0.001:(key==='capHeight'&&l.binding)?0.125:catalog.integer.includes(key)?1:0.1;}}
  input.id='field-'+key;if((key==='x'||key==='y')&&!e)input.disabled=true;
  input.onchange=()=>{const value=key==='text'?input.value:key==='color'?parseInt(input.value.slice(1),16):Number(input.value);if(input.checkValidity())change(key,value);};
  const reset=document.createElement('button');reset.textContent='Reset';reset.title='Restore the immutable integrated baseline for this field';reset.onclick=()=>resetField(key);line.append(input,reset);box.append(label,line);$('fields').append(box);
 }
}
for(const s of [...catalog.scenes].sort((a,b)=>Number(!!b.contexts.length)-Number(!!a.contexts.length)))$('scene').add(new Option(s.title+(s.contexts.length?' · Game context':' · Isolated only'),s.token));
function syncContext(){
 const available=catalog.contexts.filter(c=>scene.contexts.includes(c.id));$('mode').options[0].disabled=!available.length;$('mode').options[0].textContent=available.length?'Complete game menu':'Complete game menu (not captured)';
 $('context').replaceChildren();for(const c of available)$('context').add(new Option(c.title,c.id));
 if(!available.some(c=>c.id===contextId))contextId=available.find(c=>c.screenId==='outrun-select-33')?.id??available[0]?.id??null;
 if($('mode').value==='isolated')contextId=null;
 $('context').value=contextId??'';$('context').disabled=!contextId;$('frame').disabled=!!contextId;$('frame').value=contextId?activeContext().instances.find(i=>i.token===scene.token).frame:frame;
 $('context-help').textContent=contextId?'Screen coordinates start at the game canvas edges. Original / New keeps your draft and switches locally. Click text to select its layer; drag to move it.':available.length?'Isolated authored layer. X and Y still use the 640 × 480 screen canvas.':'No game capture for this layer yet. Isolated preview; X and Y use the 640 × 480 screen canvas.';
}
function setScene(token){scene=catalog.scenes.find(s=>s.token===Number(token));frame=scene.frame;$('scene').value=token;$('frame').max=scene.frames-1;if(!scene.labels.includes(selected))selected=scene.labels[0];result=null;selectedElement=null;syncContext();refresh();schedule();}
$('mode').onchange=()=>{result=null;selectedElement=null;syncContext();schedule();};$('context').onchange=()=>{contextId=$('context').value;result=null;selectedElement=null;syncContext();schedule();};
$('scene').onchange=()=>setScene($('scene').value);$('frame').onchange=()=>{frame=Math.max(0,Math.min(scene.frames-1,Number($('frame').value)));selectedElement=null;schedule();};$('search').oninput=list;$('all').onchange=list;
function schedule(){clearTimeout(timer);++revision;$('status').textContent='Updating new lettering…';timer=setTimeout(render,60);}
async function post(path,payload){const response=await fetch(path,{method:'POST',headers:{'Content-Type':'application/json'},body:JSON.stringify(payload)});const data=await response.json();if(!response.ok)throw Error(data.error);return data;}
async function loadImage(url){if(!imageCache.has(url))imageCache.set(url,(async()=>{const im=new Image();im.src=url;await im.decode();return im;})());const task=imageCache.get(url);imageCache.delete(url);imageCache.set(url,task);trim(imageCache,128);return task;}
async function snapshot(data){const images=new Map();await Promise.all([...new Set(data.quads.map(q=>q.texture))].map(async id=>images.set(id,await loadImage(`/textures/${id}.png?v=${data.textureRevision}`))));return {data,textures:images,background:data.background?await loadImage(data.background):null};}
function trim(map,max){while(map.size>max)map.delete(map.keys().next().value);}
function preloadOriginal(key,payload){
 if(originalCache.has(key)||originalLoading.has(key))return;
 const context=activeContext();
 const task=(async()=>{
  const data=context?{quads:[],elements:[],background:`/game-contexts/original/${context.id}.jpg`,textureRevision:'original'}:await post('/api/lettering/render',{...payload,draft:catalog.baseline,original:true});
  originalCache.set(key,await snapshot(data));trim(originalCache,8);if(key===pose()&&view==='retail'){draw();updateStatus();}
 })().catch(error=>{if(key===pose())$('status').textContent=error.message;}).finally(()=>originalLoading.delete(key));originalLoading.set(key,task);
}
async function render(){
 const rev=++revision,key=pose(),payload={draft:clone(draft),scene:scene.token,frame,...(contextId?{context:contextId}:{})};
 preloadOriginal(key,payload);
 try{
  const cacheKey=key+'|'+JSON.stringify(draft.edits);let snap=editedCache.get(cacheKey);
  if(!snap){const data=await post('/api/lettering/render',payload);snap=await snapshot(data);editedCache.set(cacheKey,snap);trim(editedCache,8);}
  if(rev!==revision||key!==pose())return;
  currentSnapshot=snap;result=snap.data;applyPositions();
  if(!result.elements.some(e=>e.id===selectedElement))selectedElement=result.elements.find(e=>e.label===selected)?.id??result.elements[0]?.id??null;
  if(element())selected=element().label;refresh();draw();updateStatus();
 }catch(error){if(rev===revision)$('status').textContent=error.message;}
}
function tinted(im,color){if((color&0xffffff)===0xffffff)return im;let colors=tintCache.get(im);if(!colors){colors=new Map();tintCache.set(im,colors);}if(colors.has(color))return colors.get(color);const c=document.createElement('canvas');c.width=im.width;c.height=im.height;const g=c.getContext('2d');g.drawImage(im,0,0);g.globalCompositeOperation='multiply';g.fillStyle='#'+(color&0xffffff).toString(16).padStart(6,'0');g.fillRect(0,0,c.width,c.height);g.globalCompositeOperation='destination-in';g.drawImage(im,0,0);colors.set(color,c);trim(colors,4);return c;}
function paint(q){const im=textures.get(q.texture);if(!im)return;const v=q.vertices,color=v[0][4],source=tinted(im,color);const [p,a,b]=v,du1=(a[2]-p[2])*im.width,dv1=(a[3]-p[3])*im.height,du2=(b[2]-p[2])*im.width,dv2=(b[3]-p[3])*im.height,det=du1*dv2-du2*dv1;
 ctx.save();ctx.globalAlpha=(color>>>24)/255;
 if(Math.abs(det)<1e-7){const x=Math.min(...v.map(p=>p[0])),y=Math.min(...v.map(p=>p[1])),w=Math.max(...v.map(p=>p[0]))-x,h=Math.max(...v.map(p=>p[1]))-y,u=Math.min(...v.map(p=>p[2]))*im.width,t=Math.min(...v.map(p=>p[3]))*im.height;ctx.drawImage(source,u,t,Math.max(1,Math.max(...v.map(p=>p[2]))*im.width-u),Math.max(1,Math.max(...v.map(p=>p[3]))*im.height-t),x,y,w,h);}
 else{const dx1=a[0]-p[0],dy1=a[1]-p[1],dx2=b[0]-p[0],dy2=b[1]-p[1],aa=(dx1*dv2-dx2*dv1)/det,bb=(dy1*dv2-dy2*dv1)/det,cc=(dx2*du1-dx1*du2)/det,dd=(dy2*du1-dy1*du2)/det;const ordered=[v[0],v[1],v[3],v[2]];ctx.beginPath();ordered.forEach((p,i)=>i?ctx.lineTo(p[0],p[1]):ctx.moveTo(p[0],p[1]));ctx.closePath();ctx.clip();ctx.transform(aa,bb,cc,dd,p[0]-aa*p[2]*im.width-cc*p[3]*im.height,p[1]-bb*p[2]*im.width-dd*p[3]*im.height);ctx.drawImage(source,0,0);}ctx.restore();}
function transform(){const scale=canvas.height/480;return {scale,pad:(canvas.width-640*scale)/2};}
function bounds(q){const v=q.vertices;return {x:Math.min(...v.map(v=>v[0])),y:Math.min(...v.map(v=>v[1])),w:Math.max(...v.map(v=>v[0]))-Math.min(...v.map(v=>v[0])),h:Math.max(...v.map(v=>v[1]))-Math.min(...v.map(v=>v[1]))};}

function draw(){
 const snap=view==='edited'?currentSnapshot:originalCache.get(pose());ctx.fillStyle='#41494c';ctx.fillRect(0,0,canvas.width,canvas.height);if(!snap)return;
 textures=snap.textures;background=snap.background;const data=snap.data;
 if(background){const width=canvas.height*background.width/background.height;ctx.drawImage(background,(canvas.width-width)/2,0,width,canvas.height);}
 const {scale,pad}=transform();ctx.save();ctx.translate(pad,0);ctx.scale(scale,scale);if(background){ctx.beginPath();ctx.rect(0,0,640,480);ctx.clip();}
 for(const q of data.quads)paint(q);
 if(view==='edited'&&$('guides').checked)for(const e of result?.elements??[]){const b=e.bounds;ctx.strokeStyle=e.id===selectedElement?'#ffe271':'#6dcaec88';ctx.lineWidth=(e.id===selectedElement?2:1)/scale;ctx.strokeRect(b[0],b[1],b[2]-b[0],b[3]-b[1]);}ctx.restore();
}
function resize(){[canvas.width,canvas.height]=$('resolution').value.split(',').map(Number);const z=$('zoom').value,k=z==='fit'?Math.max(.01,Math.min(1,($('viewport').clientWidth-30)/canvas.width,($('viewport').clientHeight-30)/canvas.height)):Number(z);canvas.style.width=canvas.width*k+'px';canvas.style.height=canvas.height*k+'px';draw();}
$('resolution').onchange=resize;$('zoom').onchange=resize;new ResizeObserver(resize).observe($('viewport'));$('guides').onchange=draw;
function point(event){const r=canvas.getBoundingClientRect(),{scale,pad}=transform();return {x:((event.clientX-r.left)*canvas.width/r.width-pad)/scale,y:(event.clientY-r.top)*canvas.height/r.height/scale};}
canvas.onpointerdown=event=>{
 if(view!=='edited'||!result)return;const p=point(event),q=[...(result.hitQuads??result.quads)].reverse().find(q=>{const b=q.inkBounds??[bounds(q).x,bounds(q).y,bounds(q).x+bounds(q).w,bounds(q).y+bounds(q).h];return q.label!==undefined&&p.x>=b[0]&&p.x<=b[2]&&p.y>=b[1]&&p.y<=b[3];});if(!q)return;
 if(q.scene&&q.scene!==scene.token){const screenId=activeContext()?.screenId;setScene(q.scene);const target=catalog.contexts.find(c=>c.screenId===screenId&&scene.contexts.includes(c.id));if(target){contextId=target.id;syncContext();}selected=q.label;selectedElement=q.element;return;}
 choose(q.label,q.element);const e=element();if(!e)return;checkpoint();drag={p,x:e.position.x,y:e.position.y,id:e.id};canvas.setPointerCapture(event.pointerId);
};
canvas.onpointermove=event=>{if(!drag)return;const p=point(event);draft.positions[drag.id]={x:Math.round((drag.x+p.x-drag.p.x)*1000)/1000,y:Math.round((drag.y+p.y-drag.p.y)*1000)/1000};applyPositions();persist();inspector();refresh(false);draw();updateStatus();};
canvas.onpointerup=()=>{drag=null;refresh(false);};canvas.onpointercancel=()=>drag=null;
function setView(next){view=next;refresh(false);draw();if(view==='retail'&&!originalCache.has(pose()))$('status').textContent='Loading original reference…';else updateStatus();}
$('edited').onclick=()=>setView('edited');$('retail').onclick=()=>setView(view==='retail'?'edited':'retail');
$('reset').onclick=()=>{checkpoint();delete draft.edits[source(selected).key];if(selectedElement)delete draft.positions[selectedElement];view='edited';persist();refresh();schedule();};
$('reset-all').onclick=()=>{checkpoint();draft=clone(catalog.baseline);view='edited';persist();refresh();schedule();};
$('undo').onclick=()=>{future.push(clone(draft));draft=history.pop();persist();refresh();schedule();};$('redo').onclick=()=>{history.push(clone(draft));draft=future.pop();persist();refresh();schedule();};
function download(blob,name){const a=document.createElement('a');a.href=URL.createObjectURL(blob);a.download=name;a.click();setTimeout(()=>URL.revokeObjectURL(a.href),1000);}
$('export').onclick=()=>download(new Blob([JSON.stringify(draft,null,2)+'\n'],{type:'application/json'}),'menu-lettering-layout.json');
$('save').onclick=async()=>{try{await post('/api/lettering/save',draft);persist();$('status').textContent='Draft saved. Game files are unchanged.';}catch(error){$('status').textContent=error.message;}};
$('import').onclick=()=>$('file').click();$('file').onchange=async()=>{try{const loaded=JSON.parse(await $('file').files[0].text());const validated=await post('/api/lettering/validate',loaded);checkpoint();draft=validated;view='edited';persist();refresh();schedule();}catch(error){$('status').textContent=error.message;}};
$('capture').onclick=()=>{const guides=$('guides').checked;$('guides').checked=false;draw();canvas.toBlob(blob=>download(blob,'menu-lettering.png'));$('guides').checked=guides;draw();};
setScene(scene.token);resize();
