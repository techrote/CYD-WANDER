/* Local-only browser adapter for the same C++ game that runs on the CYD. */
'use strict';
(async function () {
  const $ = id => document.getElementById(id);
  const canvas = $('game'), context = canvas.getContext('2d', { alpha: false });
  const loading = $('loading');
  const regionNames = ['CRYSTAL FLOODLANDS', 'BASALT CATHEDRAL', 'MYCELIAL EXPANSE', 'CLOUDFALL GORGE', 'OBSIDIAN METROPOLIS', 'SPECTRAL DUNES', 'AETHER TERRACES', 'SILENT FOUNDRY', 'VERDANT MECHANISM', 'FAR LANTERN OBSERVATORY', 'BROKEN MERIDIAN', 'COPPERGLASS DELTA', 'ASHEN SIGNAL WORKS', 'LAST CROSSING', 'RAINCATCHER CROWN', 'THE WILLOW ENGINE'];
  const keys = {KeyW:0,ArrowUp:0,KeyS:1,ArrowDown:1,KeyA:2,ArrowLeft:2,KeyD:3,ArrowRight:3,Space:4,Escape:5,KeyM:6,KeyJ:7,KeyH:8,Enter:9,KeyR:10,KeyP:11,KeyL:12};
  const slotKey = i => 'cyd-wander.journal.' + i;
  const heldCodes = new Set();
  let module, activePointer = null, lastTime = 0, lastFrame = 0, lastUi = 0, lastObjective = '', destroyed = false, fractionalMs = 0;
  let storageUsable = true;
  const decode = value => {
    if (typeof value !== 'string' || ![module._wander_legacy_record_size(),module._wander_far_record_size(),module._wander_hidden_record_size(),module._wander_record_size()].includes(value.length/2) || !/^[0-9a-f]+$/i.test(value)) return new Uint8Array();
    return Uint8Array.from(value.match(/../g), byte => parseInt(byte, 16));
  };
  const encode = value => Array.from(value, byte => byte.toString(16).padStart(2,'0')).join('');
  function status(text, error = false) { $('save-status').textContent = text; $('save-status').parentElement.classList.toggle('error', error); }
  function announce(text) { $('announcement').textContent = text; }
  function tool(action) { module._wander_tool(action); refreshUi(); canvas.focus({preventScroll:true}); }
  function nativeControl(target) { return target instanceof Element && !!target.closest('input,button,a,select,textarea,[contenteditable="true"]'); }
  function pointerPosition(event) { const rect=canvas.getBoundingClientRect(); return [Math.max(0,Math.min(319,Math.floor((event.clientX-rect.left)*320/rect.width))), Math.max(0,Math.min(239,Math.floor((event.clientY-rect.top)*240/rect.height)))]; }
  function releasePointer() {
    const previous=activePointer;activePointer=null;
    if(previous!==null&&canvas.hasPointerCapture(previous))canvas.releasePointerCapture(previous);
    if(module)module._wander_pointer(0,0,0);
  }
  function releaseKeys() {
    const heldActions=new Set([...heldCodes].map(code=>keys[code]));heldCodes.clear();
    for(const action of heldActions)module._wander_key(action,0);
  }
  function saveIfNeeded() {
    if (!module._wander_needs_save()) return;
    try {
      const address=module._wander_record(), size=module._wander_record_size(), slot=module._wander_save_slot();
      const bytes=module.HEAPU8.slice(address,address+size), value=encode(bytes);
      localStorage.setItem(slotKey(slot), value);
      if(localStorage.getItem(slotKey(slot))!==value)throw new Error('Save verification failed');
      module._wander_saved(1);status('JOURNAL SAVED');storageUsable=true;
    } catch(error) {
      module._wander_saved(0);storageUsable=false;status('BACK UP YOUR JOURNAL',true);
      announce('Browser storage is unavailable. You can keep playing and use Back up journal to save a file.');
    }
  }
  function refreshUi() {
    const region=module._wander_region(), beacons=module._wander_beacons(),surveys=module._wander_surveys(),relics=module._wander_relics(),complete=module._wander_complete();
    $('beacons').innerHTML=String(beacons).padStart(2,'0')+'<span>/06</span>';
    $('surveys').innerHTML=String(surveys).padStart(2,'0')+'<span>/18</span>';
    $('relics').innerHTML=String(relics).padStart(2,'0')+'<span>/06</span>';
    $('region-name').textContent=regionNames[region];
    document.querySelector('.edition span').textContent=String(region+1).padStart(2,'0')+(region<6?' / 06':region<10?' / 10':region<14?' / 14':' / 16');
    document.querySelectorAll('.region').forEach((item,i)=>item.classList.toggle('current',i===region));
    const objective=module.ccall('wander_objective','string',[],[]);
    $('objective').textContent=objective;
    $('journey-state').textContent=complete?'THE LIGHTS ANSWER':beacons?'ON THE OLD TRAILS':'READY TO DEPART';
    const farStarted=module._wander_far_started(),farComplete=module._wander_far_complete();
    $('far-reaches').hidden=!complete&&!farStarted;
    $('far-progress').textContent=farStarted
      ? module._wander_far_beacons()+'/4 LIGHTS · '+module._wander_far_surveys()+'/12 SITES · '+module._wander_far_relics()+'/4 KEEPSAKES'+(farComplete?' · THE FAR LIGHTS ANSWER':'')
      : 'AFTER HOMECOMING: OPEN THE ATLAS AND CHOOSE FAR LANTERNS';
    const hiddenStarted=module._wander_hidden_started(),hiddenComplete=module._wander_hidden_complete();
    const livingStarted=module._wander_living_started(),livingComplete=module._wander_living_complete();
    $('living-reaches').hidden=!hiddenComplete&&!livingStarted;
    $('living-progress').textContent=livingStarted?((module._wander_living_repairs()&1?'LIFT HOLDS':'LIFT AWAITS REPAIR')+' · '+(module._wander_living_repairs()&2?'GARDEN HOLDS':'GARDEN AWAITS REPAIR')+(livingComplete?' · A VALLEY THAT CAN REST':'')):'A SHARED WATER NETWORK OPENS AFTER THE COMMON ROAD.';
    $('hidden-reaches').hidden=!farComplete&&!hiddenStarted;
    $('hidden-progress').textContent=hiddenStarted
      ? module._wander_hidden_restored()+'/4 WAYS RESTORED · '+module._wander_hidden_discoveries()+' FIELD RECORDS'+(hiddenComplete?' · THE HIDDEN WAYS REMAIN OPEN':'')
      : 'AFTER THE FAR LIGHTS ANSWER: CHOOSE THE HIDDEN WAYS IN THE ATLAS';
    const screen=module._wander_screen(),exploring=screen===1||screen===2;
    $('atlas-button').disabled=!exploring;$('journal-button').disabled=!exploring;
    $('help-button').disabled=!(exploring||screen===0);
    $('menu-button').disabled=[0,6,7,8].includes(screen);
    $('menu-button').innerHTML='<span>☰</span> '+(screen===1?'PAUSE':screen===2?'RESUME':'BACK')+' <kbd>ESC</kbd>';
    if(objective!==lastObjective){lastObjective=objective;announce(objective);}
  }
  function frame(now) {
    if(destroyed)return;
    if(!document.hidden){
      const delta=lastTime?Math.min(100,Math.max(0,now-lastTime))+fractionalMs:0;
      const elapsed=Math.floor(delta);fractionalMs=delta-elapsed;module._wander_tick(elapsed);
      if(now-lastFrame>=1000/30){
        const address=module._wander_frame();
        const pixels=new Uint8ClampedArray(module.HEAPU8.buffer,address,320*240*4);
        context.putImageData(new ImageData(pixels,320,240),0,0);lastFrame=now;
      }
      saveIfNeeded();
      if(now-lastUi>=350){refreshUi();lastUi=now;}
    }
    lastTime=now;requestAnimationFrame(frame);
  }
  try {
    module=await createWander();
    let a=new Uint8Array(),b=new Uint8Array();
    try {a=decode(localStorage.getItem(slotKey(0)));b=decode(localStorage.getItem(slotKey(1)));}
    catch(error){storageUsable=false;status('BACK UP YOUR JOURNAL',true);}
    if(!module.ccall('wander_init','number',['array','number','array','number'],[a,a.length,b,b.length]))throw new Error('The terrain could not be initialized.');
    loading.classList.add('hidden');
    canvas.addEventListener('pointerdown',event=>{
      if(activePointer!==null||event.isPrimary===false)return;
      if(event.button!==0&&event.pointerType==='mouse')return;
      event.preventDefault();activePointer=event.pointerId;canvas.setPointerCapture(event.pointerId);
      const [x,y]=pointerPosition(event);module._wander_pointer(1,x,y);canvas.focus({preventScroll:true});
    });
    canvas.addEventListener('pointermove',event=>{if(event.pointerId!==activePointer)return;event.preventDefault();const [x,y]=pointerPosition(event);module._wander_pointer(1,x,y);});
    canvas.addEventListener('pointerup',event=>{if(event.pointerId!==activePointer)return;event.preventDefault();const [x,y]=pointerPosition(event);module._wander_pointer(0,x,y);activePointer=null;});
    canvas.addEventListener('pointercancel',event=>{if(event.pointerId!==activePointer)return;module._wander_blur();releaseKeys();releasePointer();});
    canvas.addEventListener('lostpointercapture',event=>{if(event.pointerId!==activePointer)return;module._wander_blur();releaseKeys();releasePointer();});
    window.addEventListener('keydown',event=>{
      if(event.ctrlKey||event.altKey||event.metaKey||nativeControl(event.target))return;
      const key=keys[event.code];if(key===undefined)return;
      event.preventDefault();if(event.repeat||heldCodes.has(event.code))return;
      const alreadyHeld=[...heldCodes].some(code=>keys[code]===key);heldCodes.add(event.code);
      if(!alreadyHeld)module._wander_key(key,1);
    });
    window.addEventListener('keyup',event=>{
      const key=keys[event.code];if(key===undefined||!heldCodes.delete(event.code))return;
      if(!nativeControl(event.target))event.preventDefault();
      if(![...heldCodes].some(code=>keys[code]===key))module._wander_key(key,0);
    });
    function blur(){module._wander_blur();releaseKeys();releasePointer();saveIfNeeded();lastTime=0;fractionalMs=0;}
    window.addEventListener('blur',blur);document.addEventListener('visibilitychange',()=>{if(document.hidden)blur();lastTime=0;});
    window.addEventListener('pagehide',()=>{module._wander_key(11,1);module._wander_key(11,0);saveIfNeeded();});
    $('menu-button').addEventListener('click',()=>tool(0));
    $('atlas-button').addEventListener('click',()=>tool(1));
    $('journal-button').addEventListener('click',()=>tool(2));
    $('help-button').addEventListener('click',()=>tool(3));
    $('fullscreen').addEventListener('click',async()=>{
      try{if(document.fullscreenElement)await document.exitFullscreen();else await $('console').requestFullscreen();canvas.focus({preventScroll:true});}
      catch(error){announce('Fullscreen is unavailable in this browser.');}
    });
    function exportJournal(era=4) {
      const p=era===1?module._wander_legacy_record():era===2?module._wander_far_record():era===3?module._wander_hidden_record():module._wander_record();
      const size=era===1?module._wander_legacy_record_size():era===2?module._wander_far_record_size():era===3?module._wander_hidden_record_size():module._wander_record_size();
      if(!p){status('BACKUP UNAVAILABLE',true);return;}
      const blob=new Blob([module.HEAPU8.slice(p,p+size)],{type:'application/octet-stream'}),url=URL.createObjectURL(blob),link=document.createElement('a');
      link.href=url;link.download=era===1?'lantern-atlas-original-only.wander':era===2?'lantern-atlas-far-lanterns-only.wander':era===3?'lantern-atlas-hidden-ways-only.wander':'lantern-atlas.wander';
      document.body.appendChild(link);link.click();link.remove();setTimeout(()=>URL.revokeObjectURL(url),1000);
      status(era===1?'ORIGINAL RECOVERY COPY SAVED':era===2?'FAR LANTERNS RECOVERY COPY SAVED':'JOURNAL BACKED UP');
      announce(era===1?'Original journey recovery copy downloaded. Keep a full backup for the other journeys.':era===2?'Far Lanterns recovery copy downloaded. Hidden Ways data is omitted. Keep a full backup too.':era===3?'Hidden Ways recovery copy downloaded. Rainward Commons is omitted. Keep a full backup too.':'Complete four-journey backup downloaded.');
    }
    $('export-save').addEventListener('click',()=>exportJournal());
    $('export-legacy').addEventListener('click',()=>exportJournal(1));
    $('export-far').addEventListener('click',()=>exportJournal(2));
    $('export-hidden').addEventListener('click',()=>exportJournal(3));
    $('import-save').addEventListener('click',()=>{$('save-file').value='';$('save-file').click();});
    $('save-file').addEventListener('change',async event=>{
      const file=event.target.files[0];if(!file)return;
      if(![module._wander_legacy_record_size(),module._wander_far_record_size(),module._wander_hidden_record_size(),module._wander_record_size()].includes(file.size)){announce('This is not a valid Wander journal. Your current journey is unchanged.');status('JOURNAL NOT RECOGNISED',true);return;}
      const bytes=new Uint8Array(await file.arrayBuffer());
      if(!window.confirm('Restore this journal and replace the current journey? Back up your current journal first if you want to keep it.'))return;
      const prepared=module.ccall('wander_prepare_import','number',['array','number'],[bytes,bytes.length]);
      if(!prepared){announce('The journal failed validation. Your current journey is unchanged.');status('JOURNAL NOT RECOGNISED',true);return;}
      const destination=slotKey(module._wander_save_slot());
      const record=encode(module.HEAPU8.slice(prepared,prepared+module._wander_record_size()));
      let previous=null,writeAttempted=false,committed=false;
      try {
        previous=localStorage.getItem(destination);
        writeAttempted=true;
        localStorage.setItem(destination,record);
        if(localStorage.getItem(destination)!==record)throw new Error('Restore readback failed');
        if(!module._wander_commit_import())throw new Error('The terrain could not be initialized');
        committed=true;
      } catch(error) {
        module._wander_cancel_import();
        let recovered=!writeAttempted;
        if(writeAttempted&&!committed){
          try {
            // A refused write may have left the destination byte-exact. Do
            // not require another write merely to confirm that safe outcome.
            recovered=localStorage.getItem(destination)===previous;
            if(!recovered){
              if(previous===null)localStorage.removeItem(destination);else localStorage.setItem(destination,previous);
              recovered=localStorage.getItem(destination)===previous;
            }
          } catch(cleanupError){recovered=false;}
        }
        storageUsable=false;
        status(recovered?'RESTORE NOT SAVED':'RESTORE CLEANUP FAILED',true);
        announce(recovered?'Restore could not be saved. Your current journey and earlier journal slots are unchanged.':
          'Restore could not finish. Your live journey is unchanged, but the staged import may load on restart. Keep a full backup.');
        return;
      }
      if(committed){
        storageUsable=true;releasePointer();refreshUi();
        status('JOURNAL RESTORED');announce('Journal restored and saved. Choose Continue Journey.');canvas.focus({preventScroll:true});
      }
    });
    // Qualification uses the same public input and telemetry as the player.
    // There is no separate game implementation or progress/unlock shortcut.
    window.wanderTest={module,refreshUi,saveIfNeeded};
    document.documentElement.dataset.ready='true';
    refreshUi();requestAnimationFrame(frame);
    if(!storageUsable)announce('This browser cannot save locally. Back up your journal to keep progress.');
  } catch(error) {
    destroyed=true;loading.querySelector('strong').textContent='THE ATLAS COULD NOT OPEN';
    loading.querySelector('span').textContent='Use the complete browser package, including wander.js and app.js. '+error.message;
    console.error(error);
  }
})();
