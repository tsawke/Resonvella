// Controls a separate portable OBS test profile; never starts recording or streaming.
import fs from 'node:fs';
import path from 'node:path';
import crypto from 'node:crypto';
import {spawn} from 'node:child_process';
import {createInterface} from 'node:readline';
const root=path.resolve(import.meta.dirname,'..');
const output=path.join(root,'work/verification/phase4');
fs.mkdirSync(output,{recursive:true});
const config=JSON.parse(fs.readFileSync(path.join(root,'work/obs-portable/config/obs-studio/plugin_config/obs-websocket/config.json'),'utf8').replace(/^\uFEFF/,''));
const report={ok:false,recordingStarted:false,streamingStarted:false,scope:'Independent portable OBS, actual WASAPI input volume-meter events; no microphone recording.'};
let ws,engine,sequence=0;
const pending=new Map();
const levels=[];
const sleep=ms=>new Promise(resolve=>setTimeout(resolve,ms));
function engineRequest(method,params={}){const id=++sequence;return new Promise((resolve,reject)=>{const timer=setTimeout(()=>{pending.delete('e'+id);reject(new Error('Engine request timed out'));},8000);pending.set('e'+id,{resolve,reject,timer});engine.stdin.write(JSON.stringify({id,method,params})+'\n');});}
function request(requestType,requestData={}){const requestId='w'+(++sequence);return new Promise((resolve,reject)=>{const timer=setTimeout(()=>{pending.delete(requestId);reject(new Error('OBS request timed out: '+requestType));},8000);pending.set(requestId,{resolve,reject,timer});ws.send(JSON.stringify({op:6,d:{requestType,requestId,requestData}}));});}
function settle(key,ok,data){const item=pending.get(key);if(!item)return;pending.delete(key);clearTimeout(item.timer);if(ok)item.resolve(data);else item.reject(new Error(typeof data==='string'?data:JSON.stringify(data)));}
try{
  for(let attempt=0;attempt<25;attempt++){
    try{ws=await new Promise((resolve,reject)=>{const candidate=new WebSocket('ws://127.0.0.1:'+config.server_port);const timer=setTimeout(()=>{candidate.close();reject(new Error('Connect timeout'));},1500);candidate.onopen=()=>{clearTimeout(timer);resolve(candidate);};candidate.onerror=()=>{clearTimeout(timer);reject(new Error('OBS websocket unavailable'));};});break;}catch{await sleep(400);}
  }
  if(!ws)throw new Error('Portable OBS did not expose its configured websocket');
  await new Promise((resolve,reject)=>{
    const timer=setTimeout(()=>reject(new Error('OBS identification timeout')),8000);
    ws.onmessage=event=>{
      const packet=JSON.parse(event.data);
      if(packet.op===0){const d={rpcVersion:1,eventSubscriptions:65536};if(packet.d.authentication){const a=packet.d.authentication;const secret=crypto.createHash('sha256').update(config.server_password+a.salt).digest('base64');d.authentication=crypto.createHash('sha256').update(secret+a.challenge).digest('base64');}ws.send(JSON.stringify({op:1,d}));}
      if(packet.op===2){clearTimeout(timer);resolve();}
      if(packet.op===7)settle(packet.d.requestId,packet.d.requestStatus.result,packet.d.requestStatus.result?packet.d.responseData:packet.d.requestStatus);
      if(packet.op===5&&packet.d.eventType==='InputVolumeMeters')for(const input of packet.d.eventData.inputs)if(input.inputName==='Resonvella cable verification')levels.push({at:Date.now(),channels:input.inputLevelsMul});
    };
  });
  report.obs=await request('GetVersion');
  await sleep(1000); // Allow OBS to finish loading the portable scene collection.
  if(process.argv.includes('--connection-only')){report.ok=true;report.scope='Portable OBS websocket connection only; no audio input or route tested.';}
  else{
    engine=spawn(path.join(root,'build/native/engine/Release/resonvella-engine.exe'),['--serve'],{stdio:['pipe','pipe','pipe']});
    createInterface({input:engine.stdout}).on('line',line=>{const response=JSON.parse(line);settle('e'+response.id,response.ok,response.ok?response.result:response.error);});
    const devices=await engineRequest('devices');
    const feed=devices.find(d=>d.direction==='render'&&d.virtual_peer_id);
    if(!feed)throw new Error('No installed virtual cable pair; complete installation and reboot first');
    const peer=devices.find(d=>d.id===feed.virtual_peer_id);
    const physical=devices.filter(d=>d.direction==='capture'&&!/^(CABLE|Resonvella|MicDeck)/.test(d.name));
    const render=devices.filter(d=>d.direction==='render'&&!d.virtual_peer_id);
    const capture=physical.find(d=>d.is_default)||physical[0];
    const monitor=render.find(d=>d.is_default)||render[0];
    if(!capture||!monitor)throw new Error('A physical capture and monitor endpoint are required');
    const scene='Resonvella verification';
    const scenes=await request('GetSceneList');
    if(!scenes.scenes.some(s=>s.sceneName===scene))await request('CreateScene',{sceneName:scene});
    await request('SetCurrentProgramScene',{sceneName:scene});
    const inputs=await request('GetInputList');
    if(inputs.inputs.some(i=>i.inputName==='Resonvella cable verification')){
      await request('SetInputSettings',{inputName:'Resonvella cable verification',inputSettings:{device_id:peer.id,use_device_timing:false},overlay:false});
      const items=await request('GetSceneItemList',{sceneName:scene});
      if(!items.sceneItems.some(i=>i.sourceName==='Resonvella cable verification'))await request('CreateSceneItem',{sceneName:scene,sourceName:'Resonvella cable verification',sceneItemEnabled:true});
    }else await request('CreateInput',{sceneName:scene,inputName:'Resonvella cable verification',inputKind:'wasapi_input_capture',inputSettings:{device_id:peer.id,use_device_timing:false},sceneItemEnabled:true});
    for(const input of inputs.inputs)await request('SetInputMute',{inputName:input.inputName,inputMuted:input.inputName!=='Resonvella cable verification'});
    await request('SetInputMute',{inputName:'Resonvella cable verification',inputMuted:false});
    report.input=await request('GetInputSettings',{inputName:'Resonvella cable verification'});
    await engineRequest('load_music',{path:path.join(output,'synthetic-route-440hz.wav')});
    await engineRequest('parameters',{muted:true,monitor:false,broadcast_enabled:true,broadcast_music:true,music_db:-12});
    await engineRequest('start',{capture_id:capture.id,render_id:monitor.id,broadcast_id:feed.id,monitor:false});
    await sleep(1200);
    await engineRequest('music_transport',{playing:true,loop:true});
    report.phases=[];
    for(const [name,enabled] of [['send_on',true],['send_off',false],['send_on_again',true]]){
      await engineRequest('parameters',{broadcast_enabled:enabled});await sleep(1200);levels.length=0;await sleep(1800);
      const samples=levels.map(item=>Math.max(...item.channels.map(channel=>channel[0])));
      const maximum=Math.max(0,...samples);const average=samples.reduce((a,b)=>a+b,0)/Math.max(1,samples.length);
      report.phases.push({name,events:samples.length,maximum,average});
      if(samples.length<5||enabled&&maximum<.005||!enabled&&maximum>.0001)throw new Error('OBS input meter expectation failed: '+name);
    }
    report.snapshot=await engineRequest('status');
    await engineRequest('stop');
    await engineRequest('parameters',{noise_suppression:true,noise_suppress_db:-10,pitch_enabled:false,warmth_db:2.5,presence_db:1.5,air_db:1,reverb:.07,compressor:true,muted:false,monitor:false,broadcast_enabled:true,broadcast_music:false});
    await engineRequest('start',{capture_id:capture.id,render_id:monitor.id,broadcast_id:feed.id,monitor:false});
    await sleep(1600);levels.length=0;await sleep(2200);
    const voiceLevels=levels.map(item=>Math.max(...item.channels.map(channel=>channel[0])));
    const voiceSnapshot=await engineRequest('status');
    report.processedMicrophone={events:voiceLevels.length,maximum:Math.max(0,...voiceLevels),snapshot:voiceSnapshot,audioSaved:false};
    if(voiceSnapshot.state!=='running'||voiceLevels.length<5||report.processedMicrophone.maximum<1e-7||voiceSnapshot.meters.voice_db<=-120)throw new Error('No processed microphone signal observed in OBS');
    report.ok=true;
  }
}catch(error){report.error=String(error);process.exitCode=1;}
finally{
  if(engine){try{await engineRequest('parameters',{muted:true,monitor:false,broadcast_enabled:false});await engineRequest('stop');await engineRequest('shutdown');engine.stdin.end();}catch{engine.kill();}}
  if(ws)ws.close();
  for(const item of pending.values()){clearTimeout(item.timer);}
  fs.writeFileSync(path.join(output,process.argv.includes('--connection-only')?'obs-connection-report.json':'obs-route-report.json'),JSON.stringify(report,null,2));
  console.log(JSON.stringify({ok:report.ok,error:report.error,obsVersion:report.obs?.obsVersion,phases:report.phases}));
}
