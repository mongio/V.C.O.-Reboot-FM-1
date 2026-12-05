'use strict';
const data=JSON.parse(document.getElementById('data').textContent);
const $=id=>document.getElementById(id);
const bytes=s=>Uint8Array.from(atob(s),c=>c.charCodeAt(0));
const x=new WebAssembly.Instance(new WebAssembly.Module(bytes(data.wasm))).exports;
x.init_editor();
const label=(el,s)=>el.textContent=s;
const say=s=>label($('status'),s);
function node(tag,s){const e=document.createElement(tag);if(s!==undefined)label(e,s);return e}
function option(el,value,s){el.add(new Option(s,value))}
function action(el,fn){el.addEventListener('click',fn)}
$('install').addEventListener('click',()=>{detachMidi();if(midiAccess)midiAccess.onstatechange=null;stopAll();if(ctx?.state==='running')ctx.suspend()});
const names=data.models.map(m=>m[1]);
const drumNames=[['Kick','Snare','Closed hat','Open hat','Cymbal','Clap','Accent'],['Kick','Snare','Hi-hat','Cymbal']];
// 0.6: machine order MS SH DR SR ORGAN MAKER DDM P800 | DOD SPRING CS9 PT9; Bravissimo presets: bank 12
const DDM=6,P800=7,DOD=8,SPRING=9,BRAV=12;
// 0.7: the machines' pad order; bit 9 is ACCENT, shown first as on the machines
const ddmNames=[['Bass drum','Snare','Rim shot','High tom','Low tom','Closed hat','Open hat','Cymbal','Hand clap','Accent'],['High conga','Low conga','Timbale','Woodblock','Cowbell','High agogo','Low agogo','Cabasa','Tambourine','Accent']];
const ddmLanes=[9,0,1,2,3,4,5,6,7,8];
let ddmEdit=0;
const isKit=s=>s===2||s===3||s===DDM;
const trackNames=['MS-20','SH-101','DR-110','SR-88','110R superiore','Soundmaker','110R inferiore'];
const keys=['a','w','s','e','d','f','t','g','y','h','u','j','k','o','l','p'];
const white=[0,2,4,5,7,9,11,12,14,16,17,19,21,23];
const tones=['Do','Do♯','Re','Re♯','Mi','Fa','Fa♯','Sol','Sol♯','La','La♯','Si'];
let m=0,source=0,page=0,base=48,track=0,step=0,armed=false,variant=0;
let ctx,processor,peak=0,dirty=false,serial=0,midiAccess,midiInput,activeView=-1;
const held=new Map();
const val=(m,i)=>x.read_value(m,i);
const pattern=()=>x.select_pattern(-1);
const running=()=>!!x.vco_running();
const part=()=>armed?(track===6?4:track):source;
function audioUI(){
 const active=ctx?.state==='running';
 label($('audioState'),active?'Audio attivo':'Audio spento');
 label($('audio'),active?'Sospendi audio':'Attiva audio');
 $('audio').setAttribute('aria-pressed',String(!!active));
}
function ensureAudio(){
 try{
  if(!ctx){
   const Audio=window.AudioContext||window.webkitAudioContext;
   ctx=new Audio({sampleRate:44100,latencyHint:'interactive'});
   if(ctx.sampleRate!==44100)throw Error('È richiesto un contesto audio a 44,1 kHz.');
   processor=ctx.createScriptProcessor(1024,0,2);
   processor.onaudioprocess=e=>{
    const n=e.outputBuffer.length,ptr=x.render_audio(n);
    const samples=new Int32Array(x.memory.buffer,ptr,n*2);
    const l=e.outputBuffer.getChannelData(0),r=e.outputBuffer.getChannelData(1);
    let pk=0;for(let i=0;i<n;i++){l[i]=samples[2*i]/8388608;r[i]=samples[2*i+1]/8388608;pk=Math.max(pk,Math.abs(l[i]),Math.abs(r[i]))}
    peak=Math.max(peak*.75,pk);
   };
   processor.connect(ctx.destination);ctx.onstatechange=audioUI;
  }
  if(ctx.state!=='running')ctx.resume().then(audioUI).catch(err=>say('Audio: '+err.message));
  return true;
 }catch(err){say('Avvio audio: '+err.message);return false}
}
action($('audio'),()=>{if(ctx?.state==='running'){stopAll();ctx.suspend().then(audioUI)}else ensureAudio()});
function manualFor(n){
 if(armed)return track===6?1:track===4?2:0;
 if(partnerView&&part()===4)return 1;
 const mode=val(4,36);
 return part()===4?(mode===2?1:mode===1?2:n<val(4,9)?1:2):0;
}
function noteOn(id,n,velocity=106){
 if(held.has(id)||!ensureAudio())return;
 const s=part(),dr=isKit(s),man=manualFor(n);
 const note=dr?(s===DDM?(n%18):(n%12)%(s===2?6:4)):n;
 start(id,s,note,man,velocity);
}
function start(id,s,n,man,v){
 if(held.has(id))return;
 held.set(id,{s,n,man});
 if(armed&&!x.record_input(track,step,n,v))say('Memoria piena: 352 eventi. Cancella un passo per continuare.');
 if(s===DDM)x.ddm_pad(n,v);
 else if(s===2||s===3)x.vco_hit(s-2,n,v/127);
 else x.vco_note(s,n,v,man);
 highlight();if(armed){dirty=true;drawSteps()}
}
function noteOff(id){
 const a=held.get(id);if(!a)return;held.delete(id);
 if(![...held.values()].some(b=>a.s===b.s&&a.n===b.n&&a.man===b.man)){
  if(armed)x.record_input(track,step,a.n,0);
  if(!isKit(a.s))x.vco_release(a.s,a.n,a.man);
 }
 highlight();
}
function releaseAll(){for(const id of [...held.keys()])noteOff(id)}
function stopAll(){releaseAll();x.vco_silence();peak=0;playUI();drawSteps()}
function playUI(){label($('play'),running()?'■ Stop':'▶ Play');$('play').setAttribute('aria-pressed',running())}
function togglePlay(){if(!ensureAudio())return;x.vco_play(+!running());playUI();drawSteps()}
action($('panic'),stopAll);action($('play'),togglePlay);
function routeMode(){
 const t=val(0,34),f=val(0,35),d=val(4,37);
 return !t&&!f&&d>0?'manual':t&&f&&!d?'esp':'custom';
}
function showRoute(){
 const mode=routeMode();$('route').value=mode;
 label($('routeHelp'),mode==='manual'?'Korg e Farfisa rispondono direttamente ai tasti.':mode==='esp'?'Tieni un accordo sul manuale inferiore del Farfisa e premi Play.':'Trigger, intonazione o uscita diretta regolati individualmente.');
 $('routing').style.display=m===0||m===4?'':'none';
}
$('route').onchange=()=>{
 releaseAll();const linked=$('route').value==='esp';
 x.write_value(0,34,+linked);x.write_value(0,35,+linked);
 x.write_value(4,37,linked?0:82);x.write_value(4,36,linked?2:1);
 dirty=true;panel();showRoute();drawKeys()
};
let partnerView=false;
function presetBank(){return partnerView?BRAV:m}
action($('applyPreset'),()=>{
 const index=Number($('factory').value),bank=presetBank();
 releaseAll();
 if(!x.factory_apply(bank,index))return;
 dirty=true;panel();showRoute();drawKeys();drawKit();say('Preset: '+data.presets[bank][index]);
});
function choose(i,partner=false){
 releaseAll();partnerView=partner;m=i;x.set_machine(i);if(i<DOD)source=i;page=partner?5:0;variant=0;
 if(!armed&&i<6){track=partner?6:i;$('track').value=track}
 document.querySelectorAll('nav button').forEach(b=>{const selected=+b.dataset.part===i&&Boolean(b.dataset.partner)===partner;b.classList.toggle('sel',selected);b.setAttribute('aria-current',selected?'true':'false')});
 const [brand,name,desc]=data.models[i];
 label($('brand'),brand);label($('model'),partner?'Bravissimo!':name);label($('desc'),partner?'SuperPartner · Ritmi, accompagnamento e registri Extra Men':desc);
 $('photo').src=partner?data.bravissimo:data.images[i];$('photo').alt=partner?'Farfisa SuperPartner Bravissimo':brand+' '+name;
 const [credit,url]=partner?['Foto dell’inserzione Reverb segnalata da MatrixSynth','https://www.matrixsynth.com/2025/04/farfisa-superpartner-bravissimo.html']:data.credits[i];$('credit').replaceChildren();if(url){const a=node('a',credit);a.href=url;a.target='_blank';a.rel='noopener';$('credit').append(a)}else label($('credit'),credit);
 const patches=data.presets[presetBank()];$('presetRow').style.display=patches.length?'':'none';$('factory').replaceChildren();patches.forEach((name,n)=>option($('factory'),n,name));
 $('page').replaceChildren();(partner?[5,11,12,6,7,8,10,14]:data.panels[m].map((_,j)=>j)).forEach(j=>option($('page'),j,data.panels[m][j].name));
 panel();showRoute();drawKeys();drawKit();drawSteps();
}
function showValue(i,v,k){
 if(m===DOD&&i===0)return x.vco_delay_ms()+' ms';
 if(m===DOD&&i===5)return x.vco_delay_limit()+' ms';
 return k.labels?k.labels[v]:String(v);
}
function panel(){
 const holder=$('params');holder.replaceChildren();
 data.panels[m][page].knobs.forEach((k,j)=>{
  if(!k)return;const i=page*4+j,v=val(m,i),line=node('div'),lab=node('label',k.name);
  line.className='control';lab.htmlFor='p'+i;line.append(lab);
  const choice=k.max<=4||k.options;
  const input=node(choice?'select':'input');input.id=lab.htmlFor;line.append(input);
  let out;
  if(choice){for(let z=0;z<=k.max;z++)option(input,z,showValue(i,z,k))}
  else{input.type='range';input.min=0;input.max=k.max;out=node('output',showValue(i,v,k));line.append(out)}
  input.value=v;input.oninput=()=>{
   if(m===4&&[9,36].includes(i))releaseAll();
   x.write_value(m,i,+input.value);dirty=true;
   if(out)label(out,showValue(i,+input.value,k));
   if(m===DOD&&i>=4)panel();
   showRoute();if(m===4&&i===36)drawKeys();
   if(m===2||m===3||m===DDM)drawKit();
  };
  holder.append(line);
 });
 if(m===2&&page===2){
  const row=node('div');row.className='strip';
  for(const [text,finish] of [['Scrivi misura',0],['Fissa fine',1]]){
   const b=node('button',text);action(b,()=>{const n=x.write_bar(finish);dirty=true;panel();say((finish?'Fine della catena alla misura ':'Scritta misura ')+n+'.')});row.append(b);
  }holder.append(row);
 }
}
$('page').onchange=()=>{page=+$('page').value;panel()};
function keyButton(offset,black){
 const note=base+offset,btn=node('button');btn.className='key'+(black?' black':'');btn.dataset.note=note;
 btn.setAttribute('aria-label',tones[note%12]+(Math.floor(note/12)-1));btn.title=btn.getAttribute('aria-label');
 if(offset%12===0)btn.append(node('small',btn.title));
 if(keys[offset])btn.append(node('small',keys[offset].toUpperCase()));
 return btn;
}
function bindNote(btn,fn){
 btn.onpointerdown=e=>{if(e.button!==0)return;e.preventDefault();btn.setPointerCapture(e.pointerId);fn('ptr'+e.pointerId)};
 btn.onlostpointercapture=btn.onpointerup=btn.onpointercancel=e=>noteOff('ptr'+e.pointerId);
 btn.onclick=e=>{if(e.detail!==0)return;const id='assist'+(++serial);fn(id);setTimeout(()=>noteOff(id),380)};
}
function drawKeys(){
 const s=part(),kit=isKit(s),el=$('keys');el.replaceChildren();el.className=kit?'pads':'keys';
 label($('playTitle'),kit?'Pad ritmici':'Tastiera');label($('playSource'),(m>=DOD?'Sorgente effetti · ':'')+(s===4?(partnerView&&!armed?'Bravissimo · Inferiore':armed?(track===6?'PR-110R inferiore':'PR-110R superiore'):['PR-110R · Split','PR-110R · Superiore','PR-110R · Inferiore'][val(4,36)]):names[s]));
 label($('oct'),'Do'+(base/12-1));$('lowerOct').disabled=kit||base<=12;$('upperOct').disabled=kit||base>=96;
 if(kit){(s===DDM?[...ddmNames[0].slice(0,9),...ddmNames[1].slice(0,9)]:drumNames[s-2].slice(0,s===2?6:4)).forEach((name,i)=>{const b=node('button',name+' · '+(i+1));b.className='pad';b.dataset.lane=i;bindNote(b,id=>{if(ensureAudio())start(id,s,i,0,112)});el.append(b)})}
 else{white.forEach((o,j)=>{const b=keyButton(o,false);bindNote(b,id=>noteOn(id,base+o));el.append(b);
  if(j<white.length-1&&white[j+1]-o===2){const a=keyButton(o+1,true);a.style.left=(j+1)*100/white.length+'%';bindNote(a,id=>noteOn(id,base+o+1));el.append(a)}
 })}
 label($('keyHelp'),kit?(s===DDM?'Suona i pad con il mouse: le prime nove sono la DDM-110, le altre la DDM-220.':'Suona i pad con il mouse o con i numeri da 1 a '+(s===2?6:4)+'.'):'Tasti del computer: A W S E D F T G Y H U J K O L P. Puoi tenere premute più note.');
 highlight();
}
function highlight(){
 const active=[...held.values()].filter(a=>a.s===part());
 $('keys').querySelectorAll('button').forEach(b=>b.classList.toggle('down',active.some(a=>a.n===+(b.dataset.note??b.dataset.lane))));
}
function transpose(n){releaseAll();base=Math.max(12,Math.min(96,base+n));drawKeys()}
action($('lowerOct'),()=>transpose(-12));action($('upperOct'),()=>transpose(12));
window.addEventListener('keydown',e=>{
 if(e.ctrlKey||e.altKey||e.metaKey||e.repeat||e.target.matches('input,select,textarea'))return;
 const k=e.key.toLowerCase(),s=part(),id='key'+e.code;
 if(isKit(s)){const i=Number(k)-1,n=s===DDM?9:s===2?6:4;if(!Number.isInteger(i)||i<0||i>=n)return;e.preventDefault();if(ensureAudio())start(id,s,s===DDM?9*ddmEdit+i:i,0,110)}
 else{const i=keys.indexOf(k);if(i<0)return;e.preventDefault();noteOn(id,base+i)}
});
window.addEventListener('keyup',e=>noteOff('key'+e.code));window.addEventListener('blur',releaseAll);
document.addEventListener('visibilitychange',()=>{if(document.hidden)releaseAll()});
action($('testNote'),()=>{
 if(!ensureAudio())return;
 const linked=!armed&&routeMode()==='esp'&&(part()===0||part()===4);
 if(linked){if(!running()){x.vco_play(1);playUI()}const id='test'+(++serial);start(id,4,48,1,110);setTimeout(()=>noteOff(id),1200)}
 else{const id='test'+(++serial);noteOn(id,base+12);setTimeout(()=>noteOff(id),680)}
});
function drawKit(){
 const box=$('patternBox');const open=box.querySelector('details')?.open??true;box.replaceChildren();
 if(m===1){
  const det=node('details');det.open=false;det.append(node('summary','Sequencer locale · SH-101'));
  const entry=node('input');entry.className='songInput';entry.setAttribute('aria-label','Note della sequenza SH-101');entry.placeholder='48 55 - 60 ~ 55';
  entry.value=Array.from({length:x.local_size()},(_,i)=>{const v=x.local_note(i,-1);return v===128?'-':v===129?'~':v}).join(' ');
  const go=node('button','Applica sequenza');action(go,()=>{
    const tokens=entry.value.trim()?entry.value.trim().split(/[ ,]+/):[];
    if(tokens.length>100||tokens.some(t=>!/^([0-9]{1,3}|-|~)$/.test(t)||(Number(t)>127))){say('Usa al massimo 100 passi, con note MIDI da 0 a 127, pause (− sulla tastiera: -) o legature (~).');return}
    tokens.forEach((v,i)=>x.local_note(i,v==='-'?128:v==='~'?129:+v));x.local_length(tokens.length);x.write_value(1,24,+!!tokens.length);dirty=true;panel();say('Sequenza SH-101 aggiornata.');
  });const row=node('div');row.className='row';row.append(entry,go);det.append(row,node('p','Inserisci i numeri MIDI separati da spazi. Usa - per una pausa e ~ per una legatura. Applica la sequenza e premi Play.'));box.append(det);return;
 }
 if(m===DDM){drawDdm(open);return}
 if(m!==2&&m!==3)return;
 const k=m-2,id=k?val(3,1)*2+variant:val(2,1)*8+val(2,2);
 const n=x.kit_length(k,id),det=node('details');det.open=open;det.append(node('summary','Pattern locale · '+names[m]));
 const row=node('div');row.className='tools';const enable=node('button',val(m,0)?'Parte attiva':'Parte spenta');enable.setAttribute('aria-pressed',!!val(m,0));action(enable,()=>{x.write_value(m,0,+!val(m,0));dirty=true;panel();drawKit()});row.append(enable);
 if(k){const sel=node('select');sel.setAttribute('aria-label','Variante da modificare');option(sel,0,'Modifica A');option(sel,1,'Modifica B');sel.value=variant;sel.onchange=()=>{variant=+sel.value;drawKit()};row.append(sel)}
 const text=node('span',(k?'Memoria '+(val(3,1)+1)+' · '+(variant?'B':'A'):'Banco '+(val(2,1)?'B':'A')+' · Pattern '+(val(2,2)+1))+' / '+n+' passi');row.append(text);det.append(row);
 const scroller=node('div'),grid=node('div');scroller.className='gridscroll';grid.className='grid';grid.style.gridTemplateColumns='68px repeat('+n+', minmax(18px,1fr))';
 drumNames[k].forEach((name,l)=>{grid.append(node('label',name));for(let s=0;s<n;s++){
  const b=node('button',s+1);b.dataset.step=s;b.setAttribute('aria-label',name+', passo '+(s+1));
  const refresh=()=>{const on=!!(x.kit_step(k,id,s)&(1<<l));b.setAttribute('aria-pressed',on);b.classList.toggle('on',on)};
  refresh();action(b,()=>{x.toggle_step(k,id,s,l);dirty=true;refresh();if(!running()&&l<6&&(x.kit_step(k,id,s)&(1<<l))&&ensureAudio())x.vco_hit(k,l,.86)});grid.append(b)
 }});
 scroller.append(grid);det.append(scroller);det.append(node('p','Attiva la parte e premi Play per sentire questo ritmo.'));box.append(det)
}
function drawDdm(open){
 const box=$('patternBox'),k=ddmEdit,id=val(DDM,4*k+1),n=val(DDM,12)+1,det=node('details');det.open=open;
 det.append(node('summary','Pattern · '+(k?'DDM-220 Super Percussion':'DDM-110 Super Drums')));
 const row=node('div');row.className='tools';
 const enable=node('button',val(DDM,4*k)?'Macchina attiva':'Macchina spenta');enable.setAttribute('aria-pressed',!!val(DDM,4*k));
 action(enable,()=>{x.write_value(DDM,4*k,+!val(DDM,4*k));dirty=true;panel();drawKit()});row.append(enable);
 const sel=node('select');sel.setAttribute('aria-label','Macchina da modificare');option(sel,0,'DDM-110');option(sel,1,'DDM-220');sel.value=k;sel.onchange=()=>{ddmEdit=+sel.value;drawKit()};row.append(sel);
 row.append(node('span','Pattern '+(id+1)+' / '+n+' passi'));det.append(row);
 const scroller=node('div'),grid=node('div');scroller.className='gridscroll';grid.className='grid';grid.style.gridTemplateColumns='86px repeat('+n+', minmax(18px,1fr))';
 ddmLanes.forEach(l=>{const name=ddmNames[k][l];grid.append(node('label',name));for(let s=0;s<n;s++){
  const b=node('button',s+1);b.dataset.step=s;b.setAttribute('aria-label',name+', passo '+(s+1));
  const refresh=()=>{const on=!!(x.ddm_step(k,id,s)&(1<<l));b.setAttribute('aria-pressed',on);b.classList.toggle('on',on)};
  refresh();action(b,()=>{x.ddm_toggle(k,id,s,l);dirty=true;refresh();if(!running()&&l<9&&(x.ddm_step(k,id,s)&(1<<l))&&ensureAudio())x.ddm_pad(9*k+l,110)});grid.append(b)
 }});
 scroller.append(grid);det.append(scroller);
 det.append(node('p',x.ddm_samples()?'Suoni: i campioni di Mario (8 bit, 16 kHz).':'Suoni: sintesi a 8 bit e 16 kHz. I campioni veri si caricano solo nella versione personale.'));box.append(det)
}
function drawSteps(){
 const p=running()?x.ar_current():pattern(),n=x.pattern_length(p,0);
 $('mute').setAttribute('aria-pressed',!!x.mute_track(track,0));step=Math.min(step,n-1);$('pat').value=pattern();$('len').value=x.pattern_length(pattern(),0);
 $('steps').replaceChildren();for(let i=0;i<n;i++){
  const count=x.get_notes(p,track,i),b=node('button',i+1+(count?' •':''));
  b.dataset.step=i;b.title='Passo '+(i+1)+' · '+count+' eventi';b.setAttribute('aria-label',b.title);
  b.classList.toggle('events',!!count);b.classList.toggle('activeStep',i===step);
  action(b,()=>{step=i;drawSteps()});$('steps').append(b)
 }
 $('erase').disabled=running();$('pat').disabled=$('len').disabled=running();
 $('setChain').disabled=$('song').disabled=running();activeView=p;
}
function arm(v){
 releaseAll();x.disarm();armed=v;$('record').setAttribute('aria-pressed',armed);
 label($('record'),armed?'● In registrazione':'● Registra');drawKeys();drawSteps()
}
action($('record'),()=>arm(!armed));
$('track').onchange=()=>{releaseAll();x.disarm();track=+$('track').value;drawSteps();drawKeys()};
$('pat').onchange=()=>{releaseAll();x.select_pattern(+$('pat').value);dirty=true;step=0;drawSteps()};
$('len').onchange=()=>{x.pattern_length(pattern(),Math.round(+$('len').value));dirty=true;drawSteps()};
action($('mute'),()=>{x.mute_track(track,1);dirty=true;drawSteps()});
action($('erase'),()=>{x.erase_step(track,step);dirty=true;drawSteps()});
function songUI(){
 $('song').checked=!!x.song_mode(-1);
 $('chain').value=Array.from({length:x.song_bars(0)},(_,i)=>x.song_entry(i,-1)+1).join(' ');
}
$('song').onchange=()=>{x.song_mode(+$('song').checked);dirty=true};
action($('setChain'),()=>{
 const list=$('chain').value.trim().split(/[\s,;-]+/).map(Number);
 if(list.length>32||list.some(v=>!Number.isInteger(v)||v<1||v>8)){say('Catena: inserisci da 1 a 32 numeri compresi tra 1 e 8.');return}
 list.forEach((v,i)=>x.song_entry(i,v-1));x.song_bars(list.length);dirty=true;songUI();say('Catena song aggiornata.');
});
function download(blob,name){
 const link=node('a');link.href=URL.createObjectURL(blob);link.download=name;link.click();setTimeout(()=>URL.revokeObjectURL(link.href),3000)
}
action($('save'),()=>{
 if(armed&&running()){say('Ferma la registrazione prima di salvare la scena.');return}
 x.set_machine(m);const b=new Uint8Array(x.memory.buffer,x.scene_out(),x.scene_size());download(new Blob([b]),'VCO_Reboot_07_scena.bin');dirty=false;say('Scena esportata.');
});
$('load').onchange=async e=>{
 const file=e.target.files[0];e.target.value='';if(!file)return;
 try{
  if(file.size!==x.scene_size()&&file.size!==x.scene_old_size())throw Error('Non è una scena V.C.O. Reboot 0.3–0.7.');
  const raw=new Uint8Array(await file.arrayBuffer());new Uint8Array(x.memory.buffer,x.scene_in(),raw.length).set(raw);
  if(!x.apply_scene_len(raw.length))throw Error('La scena contiene dati non validi.');
  held.clear();arm(false);dirty=false;step=0;choose(x.get_machine());songUI();playUI();say('Scena aperta: '+file.name);
 }catch(err){say(err.message)}
};
let accessBusy=false;
function detachMidi(){if(midiInput)midiInput.onmidimessage=null;midiInput=null;for(const id of [...held.keys()])if(id.startsWith('midi'))noteOff(id)}
function connectPort(){
 detachMidi();midiInput=midiAccess?.inputs.get($('midiPort').value);
 if(!midiInput)return;
 midiInput.onmidimessage=({data:[status,n,v]})=>{
  const cmd=status>>4,id='midi'+(status&15)+'-'+n,s=part();
  if(cmd===8||(cmd===9&&!v)){noteOff(id);return}
  if(cmd===9&&v){
   if(s===DDM){const gm=[36,38,37,48,45,42,46,49,39,63,64,65,76,56,67,68,69,54],i=gm.indexOf(n);if(i>=0&&ensureAudio())start(id,s,i,0,v)}
   else if(s===2||s===3){const map={35:0,36:0,38:1,40:1,42:2,44:2,46:3,49:s===2?4:3,51:s===2?4:3,39:s===2?5:undefined};if(map[n]!==undefined&&ensureAudio())start(id,s,map[n],0,v)}
   else noteOn(id,n,v)
  }
  if(cmd===14)x.vco_bend(s,n+(v<<7));if(cmd===11&&n===1)x.vco_wheel(s,v);
  if(cmd===11&&(n===120||n===123))stopAll();
  if(s===5&&(cmd===10||cmd===13))x.vco_pressure(cmd===13?-1:n,cmd===13?n:v);
 };
 say('Ingresso MIDI: '+midiInput.name);
}
function midiList(){const el=$('midiPort'),old=el.value;el.replaceChildren();for(const p of midiAccess.inputs.values())if(p.state==='connected')option(el,p.id,p.name);if([...el.options].some(o=>o.value===old))el.value=old;el.hidden=!el.length;connectPort();if(!el.length)say('Nessuna tastiera MIDI in ingresso.')}
$('midiPort').onchange=connectPort;
action($('midi'),async()=>{if(accessBusy)return;accessBusy=true;
 try{if(!navigator.requestMIDIAccess)throw Error('Web MIDI non disponibile in questo browser.');ensureAudio();midiAccess=await navigator.requestMIDIAccess({sysex:false});midiAccess.onstatechange=midiList;midiList()}catch(err){say('MIDI: '+err.message)}finally{accessBusy=false}
});
function tick(){
 $('level').style.width=Math.min(100,Math.sqrt(peak)*130)+'%';
 if(running()){
  if(x.ar_current()!==activeView)drawSteps();
  const pos=x.ar_position();
  $('steps').querySelectorAll('button').forEach(b=>b.classList.toggle('current',+b.dataset.step===pos));
  if(m===DDM){const n=val(DDM,12)+1;$('patternBox').querySelectorAll('[data-step]').forEach(b=>b.classList.toggle('current',false))}
  if(m===2||m===3){const n=$('patternBox').querySelector('.grid')?.style.gridTemplateColumns.match(/repeat\((\d+)/);const length=n?+n[1]:16;const local=(x.vco_position(m-2)+length-1)%length;$('patternBox').querySelectorAll('[data-step]').forEach(b=>b.classList.toggle('current',+b.dataset.step===local))}
 }else document.querySelectorAll('.current').forEach(b=>b.classList.remove('current'));
}
names.forEach((name,i)=>{if(i===0||i===DOD)$('nav').append(node('h2',i===0?'Strumenti':'Effetti'));const b=node('button',name);b.dataset.part=i;action(b,()=>choose(i));$('nav').append(b);if(i===4){const sub=node('button','Bravissimo!');sub.dataset.part=i;sub.dataset.partner='1';action(sub,()=>choose(i,true));$('nav').append(sub)}});
trackNames.forEach((s,i)=>option($('track'),i,s));for(let i=0;i<8;i++)option($('pat'),i,'P'+(i+1));
$('src').href='data:application/zip;base64,'+data.source;
choose(0);songUI();playUI();setInterval(tick,120);
