"""Probe an installed virtual microphone. Only synthetic WAV audio is saved."""
from pathlib import Path
import json
import math
import os
import queue
import struct
import subprocess
import threading
import time
import wave

ROOT = Path(__file__).resolve().parents[1]
OUT = ROOT / 'work/verification/phase4'
ENGINE = ROOT / 'build/native/engine/Release/resonvella-engine.exe'
PROBE = ROOT / 'build/native/engine/Release/resonvella-capture-probe.exe'

def main():
    OUT.mkdir(parents=True, exist_ok=True)
    engine = subprocess.Popen([str(ENGINE), '--serve'], stdin=subprocess.PIPE, stdout=subprocess.PIPE, stderr=subprocess.PIPE, text=True, encoding='utf-8')
    capture_probe = None
    sequence = 0
    report = {'ok': False, 'audio_saved': 'Synthetic 440 Hz WAV only; no microphone recording', 'phases': []}
    def request(method, params=None):
        nonlocal sequence
        sequence += 1
        engine.stdin.write(json.dumps({'id': sequence, 'method': method, 'params': params or {}})+'\n')
        engine.stdin.flush()
        response = json.loads(engine.stdout.readline())
        if not response['ok']: raise RuntimeError(response['error'])
        return response['result']
    try:
        devices = request('devices')
        report['devices'] = devices
        feed = next((d for d in devices if d['direction']=='render' and d.get('virtual_peer_id')), None)
        if not feed:
            report['blocked'] = 'No recognized installed virtual render/capture pair. Complete installation/reboot, then rerun.'
            return
        peer = next(d for d in devices if d['id']==feed['virtual_peer_id'])
        physical_inputs = [d for d in devices if d['direction']=='capture' and not d['name'].startswith(('CABLE','Resonvella','MicDeck'))]
        physical_outputs = [d for d in devices if d['direction']=='render' and d['id']!=feed['id'] and not d.get('virtual_peer_id')]
        source = next((d for d in physical_inputs if d['is_default']), physical_inputs[0])
        monitor = next((d for d in physical_outputs if d['is_default']), physical_outputs[0])
        report['selection'] = {'physical_input':source,'monitor':monitor,'virtual_feed':feed,'virtual_microphone':peer}
        fixture = OUT/'synthetic-route-440hz.wav'
        with wave.open(str(fixture),'wb') as output:
            output.setparams((2,2,48000,0,'NONE','not compressed'))
            output.writeframes(b''.join(struct.pack('<hh',round(math.sin(i*2*math.pi*440/48000)*6553),round(math.sin(i*2*math.pi*440/48000)*6553)) for i in range(48000*2)))
        messages = queue.Queue()
        capture_probe = subprocess.Popen([str(PROBE),peer['id'],'40'],stdout=subprocess.PIPE,stderr=subprocess.PIPE,text=True,encoding='utf-8')
        def receive():
            for line in capture_probe.stdout: messages.put(json.loads(line))
        threading.Thread(target=receive,daemon=True).start()
        ready = messages.get(timeout=8)
        if not ready.get('ready'): raise RuntimeError(ready)
        request('load_music',{'path':str(fixture)})
        request('parameters',{'muted':True,'monitor':False,'broadcast_enabled':True,'broadcast_music':True,'music_db':-12})
        request('start',{'capture_id':source['id'],'render_id':monitor['id'],'broadcast_id':feed['id'],'monitor':False})
        deadline = time.monotonic()+6
        while True:
            state = request('status')
            if state['state']=='faulted': raise RuntimeError(state['error'])
            if state['state']=='running': break
            if time.monotonic()>deadline: raise TimeoutError('Audio preparation timed out')
            time.sleep(.05)
        request('music_transport',{'playing':True,'loop':True})
        def phase(name, patch, expect_tone):
            request('parameters',patch)
            # Discard transition windows and any earlier queued observations.
            time.sleep(1.1)
            while not messages.empty(): messages.get_nowait()
            windows = [messages.get(timeout=3) for _ in range(4)]
            if any('error' in item for item in windows): raise RuntimeError(windows)
            mean_rms = sum(item['rms'] for item in windows)/len(windows)
            mean_tone = sum(item['amplitude_440hz'] for item in windows)/len(windows)
            snapshot = request('status')
            result = {'name':name,'rms':mean_rms,'amplitude_440hz':mean_tone,'windows':windows,'snapshot':snapshot}
            report['phases'].append(result)
            assert snapshot['state']=='running' and snapshot['meters']['output_db']==-120, snapshot
            if expect_tone: assert mean_tone>.01 and mean_rms>.01, result
            else: assert mean_rms<.0001, result
        phase('tone_with_monitor_off',{},True)
        phase('broadcast_disabled',{'broadcast_enabled':False},False)
        phase('voice_muted_and_music_excluded',{'broadcast_enabled':True,'broadcast_music':False},False)
        phase('music_restored',{'broadcast_music':True},True)
        request('stop')
        request('parameters',{'noise_suppression':True,'noise_suppress_db':-10,'warmth_db':2.5,'presence_db':1.5,'air_db':1,'reverb':.07,'broadcast_music':False,'broadcast_enabled':True,'muted':False,'monitor':False})
        request('start',{'capture_id':source['id'],'render_id':monitor['id'],'broadcast_id':feed['id'],'monitor':False})
        time.sleep(1.5)
        while not messages.empty(): messages.get_nowait()
        windows = [messages.get(timeout=3) for _ in range(6)]
        snapshot = request('status')
        observed = any(item.get('rms',0)>1e-6 for item in windows) and snapshot['meters']['voice_db']>-120
        report['processed_microphone'] = {'nonzero_signal_observed':observed,'windows':windows,'snapshot':snapshot,'scope':'Live microphone through noise suppression/EQ/compressor/reverb, virtual capture statistics only; no listening or saved microphone audio.'}
        assert snapshot['state']=='running' and snapshot['parameters']['noise_suppression'] and snapshot['meters']['output_db']==-120, snapshot
        report['ok'] = True
        report['scope'] = 'Real installed virtual cable render/capture; synthetic send isolation and live microphone statistics. Streaming app is verified separately.'
    except Exception as error:
        report['error'] = str(error)
        raise
    finally:
        try:
            request('parameters',{'muted':True,'monitor':False,'broadcast_enabled':False})
            request('stop'); request('shutdown'); engine.communicate(timeout=5)
        finally:
            if engine.poll() is None: engine.kill(); engine.wait()
            if capture_probe and capture_probe.poll() is None: capture_probe.terminate();capture_probe.communicate(timeout=5)
            (OUT/'virtual-route-report.json').write_text(json.dumps(report,ensure_ascii=False,indent=2),encoding='utf-8')
            print(json.dumps({'ok':report['ok'],'blocked':report.get('blocked'),'error':report.get('error'),'report':str(OUT/'virtual-route-report.json')},ensure_ascii=False))

if __name__=='__main__': main()
