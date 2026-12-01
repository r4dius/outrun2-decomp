const $ = id => document.getElementById(id);
const clone = value => structuredClone(value);
const query=new URLSearchParams(location.search);
const menuSet=query.get('proposal')==='pause'?'pause-direct':query.get('proposal')==='settings'?'platform-settings':query.get('mockup')==='settings'?'settings-mockup':'current';
const platform=query.get('platform')??'ps5';
const storageKey='outrun-pause-layout'+(menuSet==='current'?'':'-'+menuSet)+(['platform-settings','pause-direct'].includes(menuSet)?'-'+platform:'');
const catalog = await fetch('/api/catalog?menuSet='+menuSet+'&platform='+encodeURIComponent(platform)).then(r=>r.json());
const schemaDefaults=Object.fromEntries(Object.entries(catalog.fields).flatMap(([group,fields])=>fields.map(([key,value])=>[group+'.'+key,value])));
const original=clone(catalog.profile), menus=catalog.menus;
original.defaults={...schemaDefaults,...original.defaults};
let profile=clone(catalog.saved_profile??original),menuId='pause',selected=0,group=catalog.platform?'content':'window',stack=[],values={},scroll=0,editing=true;
let result=null,baselineResult=null,background=null,revision=0,timer=0,history=[],showOriginal=false;
let previewChoices={},previewRefresh=120,pendingNavigation=null,motion=null,motionFrame=0,visualWindow=null;
const canvas=$('preview'),ctx=canvas.getContext('2d'),textures=new Map(),tints=new Map();
const groups={content:['Menu entries','Edit names and value choices, then move entries up or down. Geometry stays shared.'],body:['Dialog message','Body text position and scale in confirmation windows.'],slider:['Value gauges','X/Y locate the visible top-left corner relative to the row. The guide follows the measured native artwork; scaling keeps that corner fixed.'],window:['Window','Height always sets the bottom edge. Fit height to rows recalculates it once from the padding and row count. Moving the window moves its contents.'],rows:['Rows (backgrounds)','X and Y move all row backgrounds and their contents relative to the window. Visible rows limits the list; up/down arrows indicate hidden entries. Select Rows and drag a row, or Alt-drag any row.'],label:['Option names','All names use the native font renderer, including Pause. Position, maximum width and text scale are relative to the row and shared by every name. Width 0 keeps natural text size; a positive width fits long names without wrapping.'],value:['Option values','Independent baseline, column width, scale and alignment for every value.'],scrollbar:['Scrollbar','One box for both scroll indicators. X/Y move the whole box relative to the row group. Width sets the size of both arrows; Height sets their total span. Height shows the current span of the existing indicators; resetting it follows the visible list. Both ends are previewed while editing.'],arrows:['Value arrows','Left/right arrows change an option value. List scrolling uses separate up/down arrows.'],footer:['Footer and buttons','Text and icon positions, scale and size.']};
const names={x:'Horizontal position',y:'Vertical position',width:'Width',height:'Height',minRows:'Minimum rows for fitting',paddingTop:'Top padding',paddingBottom:'Bottom padding',step:'Row spacing',visible:'Visible rows',scaleX:'Horizontal scale',scaleY:'Vertical scale',color:'Color',align:'Text alignment',leftVisible:'Show left action',rightVisible:'Show right action',gap:'Text to icon gap (both sides)',leftX:'Left text adjustment',rightX:'Right text adjustment',leftIconX:'Left icon X (from left edge)',rightIconX:'Right icon X (from right edge)',iconY:'Icon Y',iconSize:'Icon size'};
const order=catalog.order??['pause','settings','controls','configuration','audio','enhancements','graphics','camera','custom-view','game','fixes','hd-packs','retry','quit','exit-game'];
const parent=catalog.parent??{settings:'pause',controls:'pause',configuration:'controls',audio:'pause',enhancements:'pause',graphics:'enhancements',camera:'enhancements','custom-view':'camera',game:'enhancements',fixes:'enhancements','hd-packs':'graphics',retry:'pause',quit:'pause'};
if(menuSet!=='current'){
 $('reset').textContent='Reset mockup layout';$('show-original').textContent='Show baseline';
 document.querySelector('.brand small').textContent='Settings mockup - not applied in game';
 $('zoom').value='fit';
}
$('menu-set').value=menuSet;
$('menu-set').onchange=()=>{location.href=$('menu-set').value==='current'?'/':$('menu-set').value==='pause-direct'?'/?proposal=pause&platform='+platform:$('menu-set').value==='platform-settings'?'/?proposal=settings&platform='+platform:'/?mockup=settings';};
try {const saved=JSON.parse(localStorage.getItem(storageKey));
 const seedMatches=!catalog.platform||!original.metadata?.seedSha256||saved?.metadata?.seedSha256===original.metadata.seedSha256;
 if(saved&&!seedMatches)localStorage.setItem(storageKey+'-previous-seed',JSON.stringify(saved));
 if(seedMatches&&saved?.schema===original.schema&&(saved.metadata?.menuSet??'current')===menuSet&&(menuSet==='current'||saved.metadata?.proposalRevision===original.metadata.proposalRevision))profile=saved;
}catch{}
// Migrate camera captions in cached drafts without changing organization or geometry.
if(catalog.platform)for(const [menu,keys] of Object.entries(profile.organization??{})){
 for(const [id,label,legacy] of [['look-around','CAMERA LOOK AROUND',['LOOK AROUND']],['smooth-views','SMOOTH CAMERA TRANSITIONS',['SMOOTH VIEWS','SMOOTH CAMERA CHANGES']]]){
  const index=keys.indexOf(id);if(index<0)continue;
  const row=profile.content?.[menu]?.rows?.[String(index)];
  if(!row?.label||legacy.includes(row.label)){
   profile.content??={};profile.content[menu]??={};profile.content[menu].rows??={};
   (profile.content[menu].rows[String(index)]??={}).label=label;
  }
 }
}
if(catalog.platform){
 $('platform').hidden=false;catalog.platforms.forEach(p=>$('platform').add(new Option(p.title,p.id)));$('platform').value=platform;
 $('platform').onchange=()=>{location.href='/?proposal='+(menuSet==='pause-direct'?'pause':'settings')+'&platform='+$('platform').value+'&menu='+encodeURIComponent(menuId);};
 $('buttons').value=catalog.platform.buttons;$('platform-note').hidden=false;$('platform-note').textContent=catalog.platform.note+' Conditional rows are shown for organization review, not as a hardware availability guarantee.';
 document.querySelector('.brand small').textContent='Settings layout · '+catalog.platform.title+' · preview only';
 if(menuSet==='pause-direct')document.querySelector('.brand small').textContent='Direct pause proposal · '+catalog.platform.title+' · preview only';
 $('approve-platform').hidden=false;
 $('refresh-context').hidden=!['windows','linux','macos','ps5','xbox'].includes(platform);
 $('preview-refresh').onchange=()=>{previewRefresh=Math.max(30,Math.min(1000,Number($('preview-refresh').value)||120));schedule();};
 $('approve-platform').onclick=async()=>{profile.metadata.reviewState=profile.metadata.reviewState==='approved'?'draft':'approved';persist();const r=await fetch('/api/save',{method:'POST',headers:{'Content-Type':'application/json'},body:JSON.stringify(profile)});const d=await r.json();if(!r.ok){profile.metadata.reviewState='draft';persist();}toast(r.ok?(profile.metadata.reviewState==='approved'?'Platform proposal approved and saved.':'Platform proposal returned to draft.'):d.error);};
}
groups.body[1]='Message bounds and text scale. Width wraps text; Height clips the message area. A size of 0 uses the native window bounds.';
groups.window[1]='Fit height to rows adjusts the height once. Auto height after moving options separately enables later recalculation. A manual Height disables automatic fitting.';
function sourceMenu(id,p=profile){const m=menus[id];return catalog.rowBank&&p.organization?.[id]?{...m,rows:p.organization[id].map(key=>({...catalog.rowBank[key],optionId:key}))}:m;}
function layer(fields={}){return {...fields,...(Object.hasOwn(fields,'window.paddingTop')&&!Object.hasOwn(fields,'rows.y')?{'rows.y':fields['window.paddingTop']}:{})};}
function migrateCentering(p){
 if(catalog.platform&&(p.metadata?.sensitivityGaugeRevision??0)<1){
  for(const [id,keys] of Object.entries(p.organization??{})){
   if(!keys.includes('sensitivity')||keys.some(k=>['effects-volume','vehicle-volume','music-volume'].includes(k)))continue;
   const f={...original.defaults,...p.defaults,...p.families?.options,...p.menus?.[id]};
   ((p.menus??={})[id]??={})['slider.x']=f['slider.x']-68*f['slider.scaleX'];
  }
  (p.metadata??={}).sensitivityGaugeRevision=1;
 }
 const buckets=[p.defaults??{},...Object.values(p.families??{}),...Object.values(p.menus??{})];
 for(const b of buckets)for(const key of Object.keys(b))if((key in schemaDefaults||key.startsWith('scrollArrows.'))&&(b[key]===null||typeof b[key]==='number'&&!Number.isFinite(b[key])))delete b[key];
 if(buckets.some(b=>Object.keys(b).some(k=>k.startsWith('scrollArrows.')))){
  for(const [id,m] of Object.entries(menus)){
   const f={...original.defaults,...p.defaults,...p.families?.[m.family],...p.menus?.[id]};
   if(!Object.keys(f).some(k=>k.startsWith('scrollArrows.')))continue;
   const target=(p.menus??={})[id]??={},width=f['scrollArrows.width']||f['scrollArrows.height']*9/8||9,up=f['scrollArrows.upY']??2,down=f['scrollArrows.downY']??0;
   const count=Math.min(sourceMenu(id,p).rows.length,Math.max(1,Math.trunc(f['rows.visible'])));
   const converted={x:f['scrollArrows.x']??-10,y:up,width,height:up===2&&down===0?0:Math.max(width*16/9,f['rows.step']*count+down-up+width*8/9)};
   for(const [key,value] of Object.entries(converted))if(![p.defaults??{},p.families?.[m.family]??{},target].some(b=>Object.hasOwn(b,'scrollbar.'+key)))target['scrollbar.'+key]=value;
  }
  for(const b of buckets)for(const key of Object.keys(b))if(key.startsWith('scrollArrows.'))delete b[key];
 }
 p.defaults={...schemaDefaults,...p.defaults};
 const legacy=(p.metadata?.editorRevision??0)<2,oldFooter=(p.metadata?.editorRevision??0)<3;
 if(p.metadata?.platform?.startsWith('switch-'))for(const [menu,rows] of Object.entries(p.organization??{})){
  if(!rows.includes('handheld-gpu'))continue;
  const kept=rows.map((r,i)=>r!=='handheld-gpu'?i:null).filter(i=>i!==null),remap=new Map(kept.map((i,j)=>[i,j])),edit=p.content?.[menu];
  if(edit?.order)edit.order=edit.order.filter(i=>remap.has(i)).map(i=>remap.get(i));
  if(edit?.rows)edit.rows=Object.fromEntries(Object.entries(edit.rows).filter(([i])=>remap.has(Number(i))).map(([i,v])=>[remap.get(Number(i)),v]));
  p.organization[menu]=kept.map(i=>rows[i]);
 }
 if(menuSet==='current'&&(p.metadata?.settingsRowsRevision??0)<1){
  const source=menus.settings.rows,aa=source.findIndex(r=>r.label==='ANTI-ALIASING'),e=p.content?.settings;
  if(aa>=0&&e){const removed=aa+1;if(e.order?.length===source.length+1)e.order=e.order.filter(i=>i!==removed).map(i=>i-(i>removed));
   e.rows=Object.fromEntries(Object.entries(e.rows??{}).filter(([i])=>Number(i)!==removed).map(([i,r])=>[Number(i)-(Number(i)>removed),r]));
   if(JSON.stringify(e.rows[aa]?.choices)===JSON.stringify(['Off','FXAA','MSAA 2x','MSAA 4x']))e.rows[aa].choices=clone(source[aa].choices);}
  (p.metadata??={}).settingsRowsRevision=1;}
 for(const [id,m] of Object.entries(menus)){if(legacy&&id==='exit-game'&&!p.menus?.[id]){(p.menus??={})[id]=clone(original.menus[id]);continue;}
 const f={...original.defaults,...layer(p.defaults),...layer(p.families?.[m.family]),...layer(p.menus?.[id])};
 if(!f['window.autoHeight']&&!['window.centerX','window.centerY','rows.centerX','rows.centerY'].some(k=>f[k]))continue;
 const n=m.family==='dialog'?0:Math.min(m.rows.length,Math.max(1,f['rows.visible'])),block=Math.max(0,n-1)*f['rows.step']+f['rows.height'];
 const h=f['window.autoHeight']?f['rows.y']+Math.max(0,Math.max(n,f['window.minRows'])-1)*f['rows.step']+f['rows.height']+f['window.paddingBottom']:f['window.height'];
 const e=(p.menus??={})[id]??={};if(f['window.autoHeight'])e['window.height']=h;if(f['window.centerX'])e['window.x']=(640-f['window.width'])/2;if(f['window.centerY'])e['window.y']=(480-h)/2;if(f['rows.centerX'])e['rows.x']=(f['window.width']-f['rows.width'])/2;
 if(f['rows.centerY']){e['rows.y']=e['window.paddingTop']=f['rows.y']+(h-f['rows.y']-f['window.paddingBottom']-block)/2;e['window.height']=h;}}
 for(const b of [p.defaults,...Object.values(p.families??{}),...Object.values(p.menus??{})]){
  for(const k of Object.keys(b))if(k.startsWith('categories.'))delete b[k];
  for(const k of ['window.centerX','window.centerY','rows.centerX','rows.centerY','window.autoHeight'])delete b[k];
  if(oldFooter){if(Object.hasOwn(b,'footer.leftX'))b['footer.leftX']-=45;if(Object.hasOwn(b,'footer.rightX'))b['footer.rightX']+=45;}}
 (p.metadata??={}).editorRevision=3;return p;}
profile=migrateCentering(profile);
function effective(id=menuId,p=profile){const f={...original.defaults,...layer(p.defaults),...layer(p.families?.[menus[id].family]),...layer(p.menus?.[id])};f['window.paddingTop']=f['rows.y'];return f;}
function currentMenu(){const p=showOriginal?original:profile,m=sourceMenu(menuId,p),e=p.content?.[menuId]??{},order=e.order??m.rows.map((_,i)=>i);return {...m,body:e.body??m.body,rows:order.map(i=>({...m.rows[i],...Object.fromEntries(Object.entries(e.rows?.[i]??{}).filter(([k])=>!catalog.strictChoices||k!=='choices')),source:i}))};}
function contentBucket(){return (profile.content??={})[menuId]??={rows:{}};}
function resetField(id){checkpoint();const scope=$('scope').value,family=menus[menuId].family;
 const keys=['rows.y','window.paddingTop'].includes(id)?['rows.y','window.paddingTop']:[id];
 const restore=(target,source,key)=>{delete target[key];if(Object.hasOwn(source??{},key))target[key]=source[key];};
 for(const key of keys){
  if(scope==='global'){profile.defaults[key]=original.defaults[key];for(const [name,fields] of Object.entries(profile.families))restore(fields,original.families?.[name],key);}
  if(scope==='family'){const fields=profile.families[family]??={};fields[key]=original.families?.[family]?.[key]??original.defaults[key];}
  if(scope==='menu'){const fields=profile.menus[menuId]??={};fields[key]=original.menus?.[menuId]?.[key]??original.families?.[family]?.[key]??original.defaults[key];}
  else for(const [name,fields] of Object.entries(profile.menus))if(scope==='global'||menus[name]?.family===family)restore(fields,original.menus?.[name],key);
 }
 persist();inspector();schedule();}

function bucket(scope=$('scope').value){if(scope==='global')return profile.defaults;if(scope==='family')return profile.families[menus[menuId].family]??={};return profile.menus[menuId]??={};}
function checkpoint(){history.push(JSON.stringify(profile));if(history.length>100)history.shift();if(catalog.platform)profile.metadata.reviewState='draft';}
function persist(){localStorage.setItem(storageKey,JSON.stringify(profile));if(catalog.platform)$('approve-platform').textContent=profile.metadata.reviewState==='approved'?'Approved · reopen review':'Approve platform';}
function toast(s){$('toast').textContent=s;$('toast').style.display='block';clearTimeout(toast.timeout);toast.timeout=setTimeout(()=>$('toast').style.display='none',4500);}
function scopedMenus(){const scope=$('scope').value;return scope==='menu'?[menuId]:Object.keys(menus).filter(id=>scope==='global'||menus[id].family===menus[menuId].family);}
function fittedRowsHeight(id){const f=effective(id),m=sourceMenu(id),count=Math.max(Math.min(m.rows.length,Math.max(1,Math.trunc(f['rows.visible']))),Math.trunc(f['window.minRows']));return Math.max(80,Math.ceil((count>0?f['rows.y']+(count-1)*f['rows.step']+f['rows.height']:0)+f['window.paddingBottom']));}
function assignField(key,value){if(key==='window.height'){const ids=new Set(scopedMenus());profile.autoFitMenus=(profile.autoFitMenus??[]).filter(id=>!ids.has(id));}const keys=['rows.y','window.paddingTop'].includes(key)?['rows.y','window.paddingTop']:[key];for(const k of keys){bucket()[k]=value;
 if($('scope').value==='global'){for(const b of Object.values(profile.families))delete b[k];for(const b of Object.values(profile.menus))delete b[k];}
 else if($('scope').value==='family')for(const [id,b] of Object.entries(profile.menus))if(menus[id]?.family===menus[menuId].family)delete b[k];}}
function setField(key,value,remember=true){if(remember)checkpoint();assignField(key,value);persist();schedule();}
function origin(key){if(Object.hasOwn(profile.menus?.[menuId]??{},key))return 'this menu';if(Object.hasOwn(profile.families?.[menus[menuId].family]??{},key))return menus[menuId].family+' family';return 'all menus';}
function scrollbarBounds(fields=effective()){
 const count=Math.min(sourceMenu(menuId).rows.length,Math.max(1,Math.trunc(fields['rows.visible'])));
 const nativeWidth=result?.scrollArrowSize?.[0]??9,nativeHeight=result?.scrollArrowSize?.[1]??8;
 const width=fields['scrollbar.width'],arrowHeight=width*nativeHeight/nativeWidth;
 return {width,height:Math.max(2*arrowHeight,fields['scrollbar.height']>0?fields['scrollbar.height']:fields['rows.step']*Math.max(0,count-1)+fields['rows.height']-2.5)};
}
function gaugeGeometry(){return result?.gauges?.find(g=>g.row===selected)??result?.gauges?.[0];}
function inspector(){const fields=effective();if(group==='slider'){const g=gaugeGeometry();if(g){fields['slider.x']+=g.offset[0]*fields['slider.scaleX'];fields['slider.y']+=g.offset[1]*fields['slider.scaleY'];}}if(group==='scrollbar')fields['scrollbar.height']=scrollbarBounds(fields).height;$('scope').closest('label').hidden=group==='content';$('scope-help').hidden=group==='content';$('objects').querySelectorAll('button').forEach(b=>b.classList.toggle('active',b.dataset.group===group));$('object-name').textContent=groups[group][0];$('object-description').textContent=group==='content'&&catalog.strictChoices?'Edit option names and organization. Values and units come from the game menu model. Geometry stays shared.':groups[group][1];$('fields').replaceChildren();
 $('scope-help').textContent=$('scope').value==='global'?'Edits replace this property for every menu, including existing exceptions.':$('scope').value==='family'?`Edits replace this property for all ${menus[menuId].family} menus, including existing exceptions.`:'Override for '+menus[menuId].title+' only. Other menus keep their shared values.';
 if(showOriginal){const note=document.createElement('p');note.textContent='Original layout preview. Select Show edited to continue editing. Your changes are retained.';$('fields').append(note);$('uniform').disabled=true;return;}$('uniform').disabled=false;
 if(group==='content'){contentInspector();return;}
 if(['window','rows'].includes(group)){const buttons=document.createElement('div');buttons.className='entry-actions';for(const [axis,title] of [['x','Center horizontally'],['y','Center vertically']]){const b=document.createElement('button');b.textContent=title;b.dataset.center=axis;b.onclick=()=>centerComponent(axis);buttons.append(b);}if(group==='window'){const b=document.createElement('button');b.id='fit-height';b.textContent='Fit height to rows';b.onclick=()=>fitHeight();buttons.append(b);}$('fields').append(buttons);}
 if(group==='window'){
  const label=document.createElement('label');label.className='scope-label';const toggle=document.createElement('input');toggle.type='checkbox';toggle.id='auto-fit-height';toggle.checked=profile.autoFitMenus?.includes(menuId)??false;
  label.append(toggle,document.createTextNode('Auto height after moving options'));toggle.onchange=async()=>{if(toggle.checked)await fitHeight({automatic:true});else{checkpoint();const ids=new Set(scopedMenus());profile.autoFitMenus=(profile.autoFitMenus??[]).filter(id=>!ids.has(id));persist();inspector();schedule();}};$('fields').append(label);
 }
 for(const [key] of catalog.fields[group]){const id=group+'.'+key,box=document.createElement('div');box.className='property';
 const head=document.createElement('div');head.className='property-top';const label=document.createElement('label');label.htmlFor='field-'+id;label.textContent=group==='rows'&&['x','y'].includes(key)?'Row group '+key.toUpperCase()+' (relative to window)':names[key]??key;
 const inherited=document.createElement('span');inherited.className='origin';inherited.textContent=id==='scrollbar.height'&&effective()[id]===0?'from visible list':origin(id);head.append(label,inherited);
 const line=document.createElement('div');line.className='property-input';let input;
 if(key==='align'){input=document.createElement('select');for(const [v,t] of ['Left','Center','Right'].entries())input.add(new Option(t,v));input.value=fields[id];}
 else{input=document.createElement('input');input.type=key==='color'?'color':['leftVisible','rightVisible'].includes(key)||id==='arrows.visible'?'checkbox':'number';
  if(input.type==='color')input.value='#'+Math.round(fields[id]).toString(16).padStart(6,'0');else if(input.type==='checkbox')input.checked=!!fields[id];else{input.value=fields[id];input.step=key.startsWith('scale')?.05:.5;}}
 input.id='field-'+id;input.dataset.field=id;

 input.addEventListener('change',()=>{let v=input.type==='checkbox'?Number(input.checked):input.type==='color'?parseInt(input.value.slice(1),16):Number(input.value);if(!Number.isFinite(v))return;if(group==='slider'&&['x','y'].includes(key)){const g=gaugeGeometry();if(g)v-=g.offset[key==='x'?0:1]*effective()['slider.scale'+key.toUpperCase()];}if(['width','height','step','scaleX','scaleY','iconSize'].includes(key))v=Math.max(((group==='body'&&['width','height'].includes(key))||(group==='label'&&key==='width')||(group==='scrollbar'&&key==='height'))?0:.1,v);if(group==='slider'&&['scaleX','scaleY'].includes(key)){const g=gaugeGeometry(),f=effective(),axis=key==='scaleX'?'x':'y';if(g){checkpoint();assignField('slider.'+axis,f['slider.'+axis]+g.offset[axis==='x'?0:1]*(f[id]-v));assignField(id,v);persist();schedule();inspector();return;}}setField(id,v);inspector();});
 const reset=document.createElement('button');reset.className='revert';reset.textContent='Reset';reset.title='Restore the original value for the selected scope';reset.dataset.reset=id;reset.onclick=()=>resetField(id);line.append(input,reset);
 if($('scope').value!=='global'){const inherit=document.createElement('button');inherit.className='inherit';inherit.textContent='Inherit';inherit.title='Remove this override and use the shared value';inherit.dataset.inherit=id;inherit.onclick=()=>{checkpoint();for(const k of ['rows.y','window.paddingTop'].includes(id)?['rows.y','window.paddingTop']:[id])delete bucket()[k];persist();inspector();schedule();};line.append(inherit);}box.append(head,line);$('fields').append(box);}
 if(group==='window'){const help=document.createElement('p');help.className='field-help';help.textContent='Fit height to rows adjusts the current height once without changing automatic fitting. Only the checkbox enables recalculation after later option moves. Manual Height disables automatic fitting. Minimum rows reserves empty space, and Visible rows caps the list; either may keep the height unchanged after a move.';$('fields').append(help);}
 if(group==='footer'){const help=document.createElement('p');help.className='field-help';help.textContent='Gap is measured from visible text to the icon box, equally on both sides. Leave both text adjustments at zero for equal spacing. Icon size and positions are independent; the right icon X is relative to the right edge.';$('fields').append(help);}
 if(group==='body'&&menus[menuId].body!==undefined)bodyInspector();
 $('objects').querySelectorAll('button').forEach(b=>b.classList.toggle('active',b.dataset.group===group));
 const changes=[];for(const [id,vals] of Object.entries(profile.menus))for(const [k,v] of Object.entries(vals))if(v!==original.menus?.[id]?.[k])changes.push(`${menus[id]?.title??id}: ${k} = ${v}`);
 $('changes').replaceChildren(...changes.slice(-12).map(t=>{const d=document.createElement('div');d.textContent=t;return d;}));
}
function centerComponent(axis){if(!result)return;checkpoint();const f=effective(),[x,y,w,h]=result.window;
 if(group==='window')assignField('window.'+axis,(axis==='x'?640-w:480-h)/2);
 else if(group==='rows'){
  if(axis==='x')assignField('rows.x',(w-result.rows[2])/2);
  else{const block=Math.max(0,result.rows[5]-1)*result.rows[4]+result.rows[3];
   // Center in the white content area, retaining the current box size.
   assignField('window.height',h);assignField('rows.y',(38+h-46-block)/2);}
 }
 persist();inspector();schedule();}
async function fitHeight({automatic=false}={}){const button=$('fit-height');button.disabled=true;try{
 const ids=scopedMenus(),heights={};
 for(const id of ids){const f=effective(id),m=sourceMenu(id);let bottom=0;
  if(m.body!==undefined){const data=await request(profile,id);bottom=f['body.y']+(f['body.height']>0?f['body.height']:data.bodyHeight*f['body.scaleY']);}
  if(m.family!=='dialog'){const count=Math.max(Math.min(m.rows.length,Math.max(1,Math.trunc(f['rows.visible']))),Math.trunc(f['window.minRows']));if(count>0)bottom=Math.max(bottom,f['rows.y']+(count-1)*f['rows.step']+f['rows.height']);}
  heights[id]=Math.max(80,Math.ceil(bottom+f['window.paddingBottom']));
 }
 checkpoint();for(const [id,h] of Object.entries(heights))(profile.menus[id]??={})['window.height']=h;if(automatic)profile.autoFitMenus=[...new Set([...(profile.autoFitMenus??[]),...ids])];persist();inspector();schedule();toast((automatic?'Automatic height enabled for ':'Height fitted once for ')+ids.length+' menu'+(ids.length===1?'':'s')+'.');
 }catch(e){toast(e.message);}finally{button.disabled=false;}}
function bodyInspector(){const box=document.createElement('div');box.className='property';const label=document.createElement('label');label.textContent='Message text';label.htmlFor='message-text';const input=document.createElement('textarea');input.id='message-text';input.maxLength=512;input.rows=4;input.value=currentMenu().body;
 input.onchange=()=>{checkpoint();contentBucket().body=input.value;persist();schedule();};const reset=document.createElement('button');reset.textContent='Reset message';reset.onclick=()=>{checkpoint();delete contentBucket().body;persist();inspector();schedule();};box.append(label,input,reset);$('fields').append(box);}
function contentInspector(){
 const menu=currentMenu();selected=Math.max(0,Math.min(selected,menu.rows.length-1));
 const list=document.createElement('div');list.className='entry-list';list.setAttribute('role','listbox');list.setAttribute('aria-label','Menu entries');
 menu.rows.forEach((r,i)=>{const b=document.createElement('button');b.className='entry'+(i===selected?' active':'');b.textContent=(i+1)+'. '+r.label;b.dataset.entry=i;b.setAttribute('role','option');b.setAttribute('aria-selected',i===selected);b.onclick=()=>{selected=i;const n=effective()['rows.visible'];if(selected<scroll)scroll=selected;if(selected>=scroll+n)scroll=selected-n+1;inspector();schedule();};list.append(b);});$('fields').append(list);
 const actions=document.createElement('div');actions.className='entry-actions';
 const changeOrder=delta=>{const to=selected+delta;if(to<0||to>=menu.rows.length)return;checkpoint();const order=menu.rows.map(r=>r.source);[order[selected],order[to]]=[order[to],order[selected]];contentBucket().order=order;selected=to;const n=effective()['rows.visible'];if(selected<scroll)scroll=selected;if(selected>=scroll+n)scroll=selected-n+1;values={};persist();inspector();schedule();};
 for(const [text,delta] of [['Move up',-1],['Move down',1]]){const b=document.createElement('button');b.textContent=text;b.disabled=selected+delta<0||selected+delta>=menu.rows.length;b.onclick=()=>changeOrder(delta);actions.append(b);}
 const reset=document.createElement('button');reset.textContent='Reset order';reset.onclick=()=>{checkpoint();const source=menu.rows[selected].source;delete contentBucket().order;selected=source;values={};persist();inspector();schedule();};actions.append(reset);$('fields').append(actions);
 const row=menu.rows[selected],source=sourceMenu(menuId).rows[row.source];
 if(catalog.rowBank&&profile.organization?.[menuId]){
  const label=document.createElement('label');label.className='scope-label';label.textContent='Move option to menu';
  const destination=document.createElement('select');destination.id='entry-destination';catalog.categories.forEach(c=>destination.add(new Option(c.title,c.id)));destination.value=menuId;
  const move=document.createElement('button');move.id='move-option';move.textContent='Move option';move.disabled=profile.organization[menuId].length<2;
  move.onclick=()=>moveOption(row.optionId,destination.value);label.append(destination,move);$('fields').append(label);
  if(row.condition){const note=document.createElement('p');note.className='field-help';note.textContent=row.condition;$('fields').append(note);}
 }
 const edit=(key,value)=>{checkpoint();const e=contentBucket();(e.rows??={})[row.source]??={};e.rows[row.source][key]=value;values={};persist();inspector();schedule();};
 const field=(key,label,value,multiline)=>{const box=document.createElement('div');box.className='property';const title=document.createElement('label');title.textContent=label;title.htmlFor='entry-'+key;
 const input=document.createElement(multiline?'textarea':'input');input.id='entry-'+key;input.value=multiline?value.join('\n'):value;input.maxLength=multiline?65536:512;if(multiline)input.rows=6;
 input.onchange=()=>edit(key,multiline?(input.value?input.value.split(/\r?\n/).slice(0,256):[]):input.value);
 const b=document.createElement('button');b.textContent='Reset';b.className='revert';b.dataset.resetText=key;b.onclick=()=>{checkpoint();const e=contentBucket();if(e.rows?.[row.source])delete e.rows[row.source][key];values={};persist();inspector();schedule();};if(key==='choices'&&catalog.strictChoices){input.readOnly=true;b.disabled=true;input.title='Read from the game menu model; use Preview value to inspect dependencies.';}box.append(title,input,b);$('fields').append(box);};
 field('label','Option name',row.label,false);field('choices','Value choices (one per line)',row.choices,true);
 if(row.choices.length){const label=document.createElement('label');label.className='scope-label';label.textContent='Preview value';const select=document.createElement('select');select.id='entry-preview';row.choices.forEach((s,i)=>select.add(new Option(s,i)));select.value=String(Math.min(values[selected]??row.index??0,row.choices.length-1));select.onchange=()=>{values[selected]=Number(select.value);if(row.optionId)previewChoices[row.optionId]=Number(select.value);schedule();};label.append(select);$('fields').append(label);}
 if(source.binding){const note=document.createElement('p');note.className='field-help';note.textContent=source.condition;$('fields').append(note);}
 const info=document.createElement('p');info.textContent=source.kind?'This entry uses a value gauge in the game. Its position and scale are edited under Value gauges.':'Text and order are saved for this menu only. Navigation stays attached to the original entry.';$('fields').append(info);
}
function moveOption(key,destination){
 if(destination===menuId)return;
 checkpoint();
 // Materialize the two edited lists so row text and ordering survive reassignment.
 const materialize=id=>{const base=sourceMenu(id),edit=profile.content?.[id]??{},order=edit.order??base.rows.map((_,i)=>i);return order.map(i=>({key:base.rows[i].optionId,edit:edit.rows?.[i]}));};
 const from=materialize(menuId),to=materialize(destination),moving=from.find(r=>r.key===key);
 const write=(id,rows)=>{profile.organization[id]=rows.map(r=>r.key);const content=profile.content??={};content[id]={rows:Object.fromEntries(rows.flatMap((r,i)=>r.edit?[[i,r.edit]]:[]))};};
 write(menuId,from.filter(r=>r.key!==key));write(destination,[...to,moving]);
 for(const id of [menuId,destination])if(profile.autoFitMenus?.includes(id))(profile.menus[id]??={})['window.height']=fittedRowsHeight(id);
 selected=Math.min(selected,profile.organization[menuId].length-1);scroll=Math.min(scroll,Math.max(0,profile.organization[menuId].length-Math.max(1,Math.trunc(effective()['rows.visible']))));values={};persist();inspector();schedule();toast('Moved to '+menus[destination].title+'.');
}
function parentOf(id){if(catalog.rowBank){const owner=catalog.categories.find(c=>sourceMenu(c.id).rows.some(r=>r.opens===id));if(owner)return owner.id;}return parent[id];}
function navigate(id,push=true){if(id!==menuId&&result&&$('transitions').checked&&!matchMedia('(prefers-reduced-motion: reduce)').matches)pendingNavigation={data:result,window:visualWindow??result.window};if(push&&id!==menuId)stack.push(menuId);menuId=id;selected=0;scroll=0;values={};baselineResult=null;
 $('menu-list').querySelectorAll('button').forEach(b=>b.classList.toggle('active',b.dataset.menu===id));
 const path=[];for(let c=id;c;c=parentOf(c))path.unshift(menus[c].title);$('crumb').textContent=path.join(' / ');inspector();schedule();}
function back(){navigate(stack.pop()??parentOf(menuId)??'pause',false);}
for(const id of order){const b=document.createElement('button');b.className='nav-item'+((menuSet==='current'?['graphics','camera','custom-view','game','fixes','hd-packs','configuration']:['custom-view']).includes(id)?' sub':'');b.textContent=menus[id].title;b.dataset.menu=id;b.onclick=()=>navigate(id);$('menu-list').append(b);}
for(const [id,[title]] of Object.entries(groups)){const b=document.createElement('button');b.className='object-item';b.dataset.group=id;b.textContent=title;b.onclick=()=>{const previewChanged=(group==='scrollbar')!==(id==='scrollbar');group=id;if(id==='slider'&&!currentMenu().rows[selected]?.kind){const i=currentMenu().rows.findIndex(r=>r.kind);if(i>=0)selected=i;}inspector();draw();if(previewChanged)schedule();};$('objects').append(b);}
function schedule(){clearTimeout(timer);timer=setTimeout(render,65);}
async function image(src){if(!textures.has(src))textures.set(src,new Promise((res,rej)=>{const im=new Image();im.onload=()=>res(im);im.onerror=()=>rej(Error('Cannot load '+src));im.src=src;}));return textures.get(src);}
async function request(p,id=menuId){const r=await fetch('/api/render',{method:'POST',headers:{'Content-Type':'application/json'},body:JSON.stringify({menuSet,menu:id,profile:p,selected,values,scroll,previewChoices,previewRefresh,previewScrollbar:group==='scrollbar'&&editing&&!showOriginal})});const data=await r.json();if(!r.ok)throw Error(data.error);return data;}
const textureUrl=(data,id)=>'/textures/'+id+'.png?v='+(data.textureRevision||0);
async function loadImages(data){const ids=[...new Set(data.quads.map(q=>q.texture))];await Promise.all(ids.map(id=>image(textureUrl(data,id))));
 const f=$('buttons').value;await Promise.all([image(`/buttons/${f}/${f==='ps'?'circle':'b'}.png`),image(`/buttons/${f}/${f==='ps'?'triangle':f==='switch'?'x':'y'}.png`),image(`/buttons/${f}/${f==='ps'?'cross':'a'}.png`)]);}
async function render(){const rev=++revision,start=performance.now();$('status').textContent='Rendering with native menu components...';
 try{const data=await request(showOriginal?original:profile);await loadImages(data);if(rev!==revision)return;result=data;
  for(const [id,row] of Object.entries(data.choiceUpdates??{})){if(catalog.rowBank?.[id]){Object.assign(catalog.rowBank[id],row);previewChoices[id]=row.index;}}
  if(catalog.strictChoices){currentMenu().rows.forEach((r,i)=>{if(r.optionId in (data.choiceUpdates??{}))values[i]=data.choiceUpdates[r.optionId].index;});if(group==='content')inspector();}
  if(group==='slider'&&!$('fields').contains(document.activeElement))inspector();
  if(pendingNavigation){motion={from:pendingNavigation.data,fromWindow:pendingNavigation.window,start:performance.now(),duration:160};pendingNavigation=null;cancelAnimationFrame(motionFrame);}
  if($('baseline').checked&&!showOriginal){baselineResult=await request(original);await loadImages(baselineResult);if(rev!==revision)return;}
  draw();const n=result.rows[5],total=menus[menuId].family==='dialog'?0:currentMenu().rows.length;
  $('status').textContent=menus[menuId].title+' - '+currentMenu().rows.length+' rows share one layout'+(showOriginal?' - original':'')+(total>n?' - showing '+(scroll+1)+'-'+Math.min(total,scroll+n)+' of '+total+'; Up/Down to scroll':'')+' - '+Math.round(performance.now()-start)+' ms';
 }catch(e){$('status').textContent=e.message;toast(e.message);}}
function tinted(im,color,id){if((color&0xffffff)===0xffffff)return im;const key=id+':'+(color&0xffffff);if(tints.has(key))return tints.get(key);const c=document.createElement('canvas');c.width=im.width;c.height=im.height;const g=c.getContext('2d');g.drawImage(im,0,0);g.globalCompositeOperation='multiply';g.fillStyle='#'+(color&0xffffff).toString(16).padStart(6,'0');g.fillRect(0,0,c.width,c.height);g.globalCompositeOperation='destination-in';g.drawImage(im,0,0);tints.set(key,c);return c;}
function clamped(source,id,color){const key='clamp:'+id+':'+(color&0xffffff);if(tints.has(key))return tints.get(key);const c=document.createElement('canvas');c.width=source.width+4;c.height=source.height+4;const g=c.getContext('2d');g.drawImage(source,2,2);g.drawImage(source,0,0,1,source.height,0,2,2,source.height);g.drawImage(source,source.width-1,0,1,source.height,source.width+2,2,2,source.height);g.drawImage(c,0,2,c.width,1,0,0,c.width,2);g.drawImage(c,0,source.height+1,c.width,1,0,source.height+2,c.width,2);tints.set(key,c);return c;}
function transitionVertices(q,source,target){
 const [sx,sy,sw,sh]=source,[tx,ty,tw,th]=target;
 const ys=q.vertices.map(v=>v[1]),top=Math.min(...ys),bottom=Math.max(...ys),footer=top>=sy+sh-52;
 const axis=(p,a,length,b,newLength,near,far)=>p<=a+near?b+p-a:p>=a+length-far?b+newLength-(a+length-p):b+near+(p-a-near)*(newLength-near-far)/Math.max(1,length-near-far);
 return q.vertices.map(v=>{let x,y;
  if(q.font){x=tx+v[0]-sx;y=footer?ty+th-(sy+sh-v[1]):ty+v[1]-sy;}
  else{x=axis(v[0],sx,sw,tx,tw,24,24);y=bottom-top>30?axis(v[1],sy,sh,ty,th,34,46):footer?ty+th-(sy+sh-v[1]):ty+v[1]-sy;}
  return [x,y,...v.slice(2)];});
}
function paint(data,alpha=1,part='all',targetWindow=null){ctx.save();ctx.globalAlpha=alpha;
 if(targetWindow){ctx.beginPath();ctx.rect(...targetWindow);ctx.clip();}
 for(const q of data.quads){if(part==='font'&&!q.font||part==='panel'&&q.font)continue;const key=textureUrl(data,q.texture),im=textures.get(key)?.resolved;if(!im)continue;const v=targetWindow?transitionVertices(q,data.window,targetWindow):q.vertices;
  const color=v[0][4],source=clamped(tinted(im,color,key),key,color);const minU=Math.min(...v.map(p=>p[2])),maxU=Math.max(...v.map(p=>p[2])),minV=Math.min(...v.map(p=>p[3])),maxV=Math.max(...v.map(p=>p[3]));
  const x=Math.min(...v.map(p=>p[0])),y=Math.min(...v.map(p=>p[1])),w=Math.max(...v.map(p=>p[0]))-x,h=Math.max(...v.map(p=>p[1]))-y;
  if(w<.01||h<.01)continue;
  const nearest=(px,py)=>v.reduce((a,b)=>Math.hypot(a[0]-px,a[1]-py)<Math.hypot(b[0]-px,b[1]-py)?a:b);
  const tl=nearest(x,y),tr=nearest(x+w,y),bl=nearest(x,y+h),flipX=tl[2]>tr[2],flipY=tl[3]>bl[3];
  ctx.save();ctx.globalAlpha=alpha*(color>>>24)/255;
  if(targetWindow){const top=Math.min(...q.vertices.map(v=>v[1])),bottom=Math.max(...q.vertices.map(v=>v[1]));if(top>=data.window[1]+38&&top<data.window[1]+data.window[3]-46&&(q.font||bottom-top<30)){ctx.beginPath();ctx.rect(targetWindow[0]+9,targetWindow[1]+38,targetWindow[2]-18,Math.max(0,targetWindow[3]-84));ctx.clip();}}
  ctx.translate(x+(flipX?w:0),y+(flipY?h:0));ctx.scale(flipX?-1:1,flipY?-1:1);
  // Native stretch modes sample one fixed atlas column or texel. Canvas
  // treats a zero-width source rectangle as empty, so retain that texel.
  const sw=(maxU-minU)*im.width,sh=(maxV-minV)*im.height;
  ctx.drawImage(source,2+(sw<1e-5?minU*im.width-.5:minU*im.width),2+(sh<1e-5?minV*im.height-.5:minV*im.height),sw<1e-5?1:sw,sh<1e-5?1:sh,0,0,w,h);ctx.restore();
 }
 const f=$('buttons').value;
 if(part!=='font')for(const [px,py,size,left] of data.icons){const action=data.leftAction??menus[menuId].left;let button=left?(['SELECT','SAVE','YES'].includes(action)?(f==='ps'?'cross':'a'):(f==='ps'?'triangle':f==='switch'?'x':'y')):(f==='ps'?'circle':'b');const im=textures.get(`/buttons/${f}/${button}.png`)?.resolved;
  const x=targetWindow?targetWindow[0]+(left?px-data.window[0]:targetWindow[2]-(data.window[0]+data.window[2]-px)):px,y=targetWindow?targetWindow[1]+targetWindow[3]-(data.window[1]+data.window[3]-py):py;
  if(im){const k=Math.min(size/im.width,size/im.height);ctx.drawImage(im,x-im.width*k/2,y-im.height*k/2,im.width*k,im.height*k);}}
 ctx.restore();}
// Keep fulfilled images beside their promise so drawing is synchronous.
const originalImage=image;image=async function(src){const p=originalImage(src),im=await p;textures.get(src).resolved=im;return im;};
function transform(){const scale=canvas.height/480;return {scale,pad:(canvas.width-640*scale)/2};}
function boxFor(g=group,row=0){if(!result)return [0,0,0,0];const f=result.fields,[x,y,w,h]=result.window,[rx,ry,rw,rh,step,n]=result.rows;
 if(g==='content')return [rx,ry,rw,Math.max(0,n-1)*step+rh];
 if(g==='body')return [x+f['body.x'],y+f['body.y'],f['body.width']>0?f['body.width']:w-28,f['body.height']>0?f['body.height']:Math.max(1,h-((f['footer.leftVisible']||f['footer.rightVisible'])?32:0)-76)];
 if(g==='slider')return gaugeGeometry()?.rect??[0,0,0,0];
 if(g==='window')return [x,y,w,h];if(g==='rows')return [rx,ry,rw,Math.max(0,n-1)*step+rh];
 if(g==='label')return [rx+f['label.x'],ry+row*step+f['label.y'],(f['label.width']>0?f['label.width']:Math.max(40,f['value.x']-f['label.x']-20)),14*f['label.scaleY']];
 if(g==='value')return [rx+f['value.x'],ry+row*step+f['value.y'],f['value.width'],14*f['value.scaleY']];
 if(g==='scrollbar')return [rx+f['scrollbar.x'],ry+f['scrollbar.y'],f['scrollbar.width'],f['scrollbar.height']>0?Math.max(f['scrollbar.height'],f['scrollbar.width']*16/9):Math.max(f['scrollbar.width']*16/9,step*Math.max(0,n-1)+rh-2.5)];
 if(g==='arrows')return [rx+f['value.x']+f['arrows.x'],ry+row*step+f['value.y']+f['arrows.y'],f['value.width']+12,10];
 return [x,y+h-46,w,30];}
function resizeCanvas(){const [w,h]=$('resolution').value.split(',').map(Number);if(canvas.width!==w||canvas.height!==h){canvas.width=w;canvas.height=h;}
 const view=$('viewport'),z=$('zoom').value==='fit'?Math.min((view.clientWidth-48)/w,(view.clientHeight-48)/h):Number($('zoom').value);canvas.style.width=w*z+'px';canvas.style.height=h*z+'px';$('canvas-wrap').style.width=w*z+'px';$('canvas-wrap').style.height=h*z+'px';$('dimensions').textContent=`${w} x ${h} - ${Math.round(z*100)}% - 1 unit = ${(h/480).toFixed(2)} px`;return z;}
function draw(){cancelAnimationFrame(motionFrame);const zoom=resizeCanvas();ctx.clearRect(0,0,canvas.width,canvas.height);ctx.fillStyle='#41494c';ctx.fillRect(0,0,canvas.width,canvas.height);
 if(background){const k=Math.max(canvas.width/background.width,canvas.height/background.height);ctx.drawImage(background,(canvas.width-background.width*k)/2,(canvas.height-background.height*k)/2,background.width*k,background.height*k);}
 if(!result)return;const {scale,pad}=transform();ctx.save();ctx.translate(pad,0);ctx.scale(scale,scale);
 if(motion){const t=Math.min(1,(performance.now()-motion.start)/motion.duration),ease=t*t*(3-2*t);visualWindow=result.window.map((v,i)=>motion.fromWindow[i]+(v-motion.fromWindow[i])*ease);
  if(t<1){paint(result,1,'panel',visualWindow);paint(motion.from,1-ease,'font',visualWindow);paint(result,ease,'font',visualWindow);motionFrame=requestAnimationFrame(draw);}
  else{motion=null;visualWindow=result.window;paint(result);}
 }else{visualWindow=result.window;paint(result);}
 if($('baseline').checked&&baselineResult&&!showOriginal)paint(baselineResult,.35);
 if(!motion&&$('guides').checked&&editing&&!showOriginal){const [x,y,w,h]=boxFor(group,Math.max(0,selected-scroll));ctx.strokeStyle='#78caff';ctx.lineWidth=1/scale;ctx.setLineDash([4/scale,3/scale]);ctx.strokeRect(x,y,w,h);ctx.setLineDash([]);ctx.fillStyle='#78caff';ctx.font='7px system-ui';ctx.fillText(groups[group][0],x,y-4);}
 ctx.restore();const handle=$('resize-handle');const resizable=!motion&&editing&&!showOriginal&&$('guides').checked&&['window','rows','label','value','slider','body','scrollbar'].includes(group);handle.hidden=!resizable;
 if(resizable){const [x,y,w,h]=boxFor(group,Math.max(0,selected-scroll));handle.style.left=(pad+(x+w)*scale)*zoom+'px';handle.style.top=((y+h)*scale)*zoom+'px';}}
function moveRow(delta){selected=(selected+delta+currentMenu().rows.length)%currentMenu().rows.length;const n=effective(menuId,showOriginal?original:profile)['rows.visible'];if(selected<scroll)scroll=selected;if(selected>=scroll+n)scroll=selected-n+1;if(group==='content')inspector();schedule();}
function stepValue(delta){const row=currentMenu().rows[selected],choices=row?.choices;if(!choices?.length)return;values[selected]=((values[selected]??row.index??0)+delta+choices.length)%choices.length;if(row.optionId)previewChoices[row.optionId]=values[selected];if(group==='content')inspector();schedule();}
function openSelected(){const row=currentMenu().rows[selected];if(row?.opens)navigate(row.opens);else if(menus[menuId].rows[row?.source]?.label==='BACK')back();else if(menus[menuId].rows[row?.source]?.label==='RETURN TO GAME')toast('Layout preview only - no race is running.');else stepValue(1);}
window.addEventListener('keydown',e=>{if(['INPUT','SELECT','TEXTAREA'].includes(e.target.tagName))return;
 if(e.ctrlKey&&e.key.toLowerCase()==='z'){e.preventDefault();if(history.length){profile=JSON.parse(history.pop());persist();inspector();schedule();}return;}
 const actions={ArrowUp:()=>moveRow(-1),ArrowDown:()=>moveRow(1),ArrowLeft:()=>stepValue(-1),ArrowRight:()=>stepValue(1),Enter:openSelected,Escape:back};if(actions[e.key]){e.preventDefault();actions[e.key]();}});
function point(e){const r=canvas.getBoundingClientRect(),t=transform();return {x:((e.clientX-r.left)*canvas.width/r.width-t.pad)/t.scale,y:(e.clientY-r.top)*canvas.height/r.height/t.scale};}
function hit(p){if(!result)return null;const [x,y,w,h]=result.window,[rx,ry,rw,rh,step,n]=result.rows,f=result.fields;
 if(p.x<x||p.x>x+w||p.y<y||p.y>y+h)return null;if(p.y>y+h-46)return {group:'footer',row:selected};
 for(const g of result.gauges??[]){const [gx,gy,gw,gh]=g.rect;if(p.x>=gx&&p.x<=gx+gw&&p.y>=gy&&p.y<=gy+gh)return {group:'slider',row:g.row};}
 const r=Math.floor((p.y-ry)/step);if(r>=0&&r<n&&p.x>=rx&&p.x<=rx+rw){return {group:p.x>=rx+f['value.x']-15?'value':'label',row:r+scroll};}return {group:'window',row:selected};}
let drag=null;
canvas.onpointerdown=e=>{if(motion)return;const p=point(e),h=hit(p);if(!h)return;selected=h.row;if(showOriginal||!editing){schedule();return;}if(group==='content'&&editing){inspector();schedule();return;}group=group==='scrollbar'?'scrollbar':e.altKey||(group==='rows'&&['label','value'].includes(h.group))?'rows':h.group;checkpoint();const fields=effective();if(group==='window'){fields['window.x']=result.window[0];fields['window.y']=result.window[1];}if(group==='rows'){fields['rows.x']=result.rows[0]-result.window[0];fields['rows.y']=result.rows[1]-result.window[1];}drag={p,fields,group};canvas.setPointerCapture(e.pointerId);inspector();draw();};
canvas.onpointermove=e=>{if(!drag)return;const p=point(e),dx=p.x-drag.p.x,dy=p.y-drag.p.y;const g=drag.group;
 if(g==='scrollbar'){assignField('scrollbar.x',drag.fields['scrollbar.x']+dx);assignField('scrollbar.y',drag.fields['scrollbar.y']+dy);}
 else if(g==='footer'){assignField('footer.leftIconX',drag.fields['footer.leftIconX']+dx);assignField('footer.rightIconX',drag.fields['footer.rightIconX']+dx);assignField('footer.y',drag.fields['footer.y']+dy);assignField('footer.iconY',drag.fields['footer.iconY']+dy);}
 else{
 assignField(g+'.x',Math.round((drag.fields[g+'.x']+dx)*2)/2);assignField(g+'.y',Math.round((drag.fields[g+'.y']+dy)*2)/2);}persist();schedule();};
canvas.onpointerup=()=>{drag=null;inspector();};canvas.ondblclick=e=>{const h=hit(point(e));if(h){selected=h.row;openSelected();}};
$('resize-handle').onpointerdown=e=>{e.preventDefault();e.stopPropagation();const p=point(e),f=effective(),initialHeight=result.window[3],initialGauge=gaugeGeometry();checkpoint();const handle=e.target;handle.setPointerCapture(e.pointerId);
 handle.onpointermove=e=>{const now=point(e),dx=now.x-p.x,dy=now.y-p.y;if(group==='window'){assignField('window.width',Math.max(116,f['window.width']+dx));assignField('window.height',Math.max(80,initialHeight+dy));}else if(group==='rows'){assignField('rows.width',Math.max(20,f['rows.width']+dx));assignField('rows.height',Math.max(2,f['rows.height']+dy/(result.rows[5]||1)));}else if(group==='body'){assignField('body.width',Math.max(1,(f['body.width']||result.window[2]-28)+dx));assignField('body.height',Math.max(1,(f['body.height']||Math.max(1,initialHeight-((f['footer.leftVisible']||f['footer.rightVisible'])?32:0)-76))+dy));}else if(group==='scrollbar'){assignField('scrollbar.width',Math.max(1,f['scrollbar.width']+dx));assignField('scrollbar.height',Math.max(1,(f['scrollbar.height']||Math.max(f['scrollbar.width']*16/9,result.rows[4]*Math.max(0,result.rows[5]-1)+f['rows.height']-2.5))+dy));}else if(group==='slider'&&initialGauge){const sx=Math.max(.1,f['slider.scaleX']*(initialGauge.rect[2]+dx)/initialGauge.rect[2]),sy=Math.max(.1,f['slider.scaleY']*(initialGauge.rect[3]+dy)/initialGauge.rect[3]);assignField('slider.x',f['slider.x']+initialGauge.offset[0]*(f['slider.scaleX']-sx));assignField('slider.y',f['slider.y']+initialGauge.offset[1]*(f['slider.scaleY']-sy));assignField('slider.scaleX',sx);assignField('slider.scaleY',sy);}else if(group==='label'){assignField('label.width',Math.max(1,(f['label.width']>0?f['label.width']:Math.max(40,f['value.x']-f['label.x']-20))+dx));assignField('label.scaleY',Math.max(.1,f['label.scaleY']+dy/14));}else{assignField(group+'.scaleX',Math.max(.1,f[group+'.scaleX']+dx/100));assignField(group+'.scaleY',Math.max(.1,f[group+'.scaleY']+dy/14));}persist();schedule();};
 handle.onpointerup=()=>{handle.onpointermove=null;inspector();};};
$('scope').onchange=inspector;$('back').onclick=back;$('mode').onclick=()=>{editing=!editing;$('mode').textContent=editing?'Edit objects':'Navigate menus';$('mode').setAttribute('aria-pressed',editing);draw();};
$('show-original').onclick=()=>{showOriginal=!showOriginal;$('show-original').textContent=showOriginal?'Show edited':menuSet==='current'?'Show original':'Show baseline';$('show-original').setAttribute('aria-pressed',showOriginal);baselineResult=null;inspector();schedule();};
for(const id of ['resolution','zoom','guides'])$(id).onchange=draw;
$('transitions').onchange=()=>{if(!$('transitions').checked){pendingNavigation=null;motion=null;draw();}};
$('buttons').onchange=()=>render();$('baseline').onchange=()=>render();$('full').onclick=()=>$('viewport').requestFullscreen();document.addEventListener('fullscreenchange',draw);window.addEventListener('resize',draw);
$('background').onchange=async e=>{const file=e.target.files[0];if(!file)return;const url=URL.createObjectURL(file);background=await image(url);URL.revokeObjectURL(url);draw();};$('clear-bg').onclick=()=>{background=null;draw();};
function download(data,type,name){const a=document.createElement('a');a.href=URL.createObjectURL(new Blob([data],{type}));a.download=name;a.click();setTimeout(()=>URL.revokeObjectURL(a.href),1000);}
$('export').onclick=()=>download(JSON.stringify(profile,null,2)+'\n','application/json',catalog.platform?(menuSet==='pause-direct'?'direct-pause-':'settings-proposal-')+platform+'.json':menuSet==='current'?'pause-menu-layout.json':'settings-mockup-layout.json');
$('save').onclick=async()=>{const r=await fetch('/api/save',{method:'POST',headers:{'Content-Type':'application/json'},body:JSON.stringify(profile)});const data=await r.json();toast(r.ok?(data.runtimeSourceUpdated?'Saved and exported to game source. Rebuild the game to apply.':'Saved: '+data.saved):data.error);};
$('capture').onclick=()=>{const guides=$('guides').checked;$('guides').checked=false;draw();canvas.toBlob(b=>{const a=document.createElement('a');a.href=URL.createObjectURL(b);a.download=`menu-${menuId}-${canvas.width}x${canvas.height}.png`;a.click();setTimeout(()=>URL.revokeObjectURL(a.href),1000);},'image/png');$('guides').checked=guides;draw();};
$('import').onclick=()=>$('import-file').click();
$('import-file').onchange=async e=>{try{
 const p=migrateCentering(JSON.parse(await e.target.files[0].text()));
 if((p.metadata?.menuSet??'current')!==menuSet)throw Error('Select the matching menu version before importing');
 if(p.schema!==original.schema)throw Error('Unsupported layout file');
 if(catalog.platform){
  if(p.metadata?.platform!==platform)throw Error('Select the matching platform before importing');
  const groups=p.organization??{},keys=Object.keys(original.organization),rows=Object.values(groups).flat();
  if(Object.keys(groups).length!==keys.length||keys.some(k=>!Array.isArray(groups[k])||!groups[k].length)||rows.length!==Object.keys(catalog.rowBank).length||new Set(rows).size!==rows.length||rows.some(k=>!Object.hasOwn(catalog.rowBank,k)))throw Error('Every supported option must occur once across the platform menus');
 }
 for(const bucket of [p.defaults,...Object.values(p.families??{}),...Object.values(p.menus??{})])for(const [k,v] of Object.entries(bucket??{}))if(!(k in schemaDefaults)||typeof v!=='number'||!Number.isFinite(v))throw Error('Invalid layout property: '+k);
 for(const [id,e] of Object.entries(p.content??{})){
  const m=sourceMenu(id,p);if(!m||typeof e!=='object')throw Error('Unknown menu content');
  const order=e.order??m.rows.map((_,i)=>i);
  if(JSON.stringify([...order].sort((a,b)=>a-b))!==JSON.stringify(m.rows.map((_,i)=>i)))throw Error('Invalid row order');
  for(const [i,r] of Object.entries(e.rows??{}))if(!m.rows[i]||Object.keys(r).some(k=>!['label','choices'].includes(k))||('label' in r&&typeof r.label!=='string')||('choices' in r&&(!Array.isArray(r.choices)||r.choices.some(t=>typeof t!=='string'))))throw Error('Invalid menu text');
 }
 checkpoint();profile=p;persist();inspector();schedule();toast('Layout imported');
}catch(err){toast(err.message);}};
$('reset').onclick=()=>{checkpoint();profile=clone(original);persist();inspector();schedule();toast('Original layout restored');};
$('uniform').onclick=()=>{checkpoint();const f=effective();profile.defaults=f;profile.families={pause:{},options:{},dialog:{}};profile.menus={};persist();inspector();schedule();toast('All menus now share this layout. You can add exceptions per menu.');};
navigate(query.get('menu') in menus?query.get('menu'):catalog.platform&&menus.settings?'settings':'pause',false);
persist();
