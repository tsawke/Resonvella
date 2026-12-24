"""Verify pinned sources and offline latency using synthetic WAVs only."""
from pathlib import Path
import hashlib
import json
import math
import random
import struct
import subprocess
import wave

ROOT=Path(__file__).resolve().parents[1]
OUT=ROOT/'work/verification/phase2'
EXE=ROOT/'build/native/engine/Release/resonvella-engine.exe'

def write_wave(path,values):
    with wave.open(str(path),'wb') as output:
        output.setparams((1,2,48000,0,'NONE','not compressed'))
        output.writeframes(b''.join(struct.pack('<h',int(max(-1,min(0.9999,x))*32768)) for x in values))

def render(source,destination,parameters):
    config=destination.with_suffix('.parameters.json')
    config.write_text(json.dumps(parameters,ensure_ascii=False,indent=2),encoding='utf-8')
    process=subprocess.run([str(EXE),'--render-effects',str(source),str(destination),str(config)],capture_output=True,text=True,encoding='utf-8',check=True)
    return json.loads(process.stdout)

def main():
    OUT.mkdir(parents=True,exist_ok=True)
    verified=[]
    for name in ['speexdsp','signalsmith-stretch','signalsmith-linear']:
        source=ROOT/'third_party'/name
        provenance=json.loads((source/'provenance.json').read_text(encoding='utf-8'))
        for relative,expected in provenance['original_file_sha256'].items():
            actual=hashlib.sha256((source/relative).read_bytes()).hexdigest()
            assert actual==expected,(name,relative)
        verified.append({'name':name,'commit':provenance['commit'],'original_files_verified':len(provenance['original_file_sha256'])})
    impulse=OUT/'synthetic-impulse.wav'
    signal=[0.0]*48000;signal[4800]=0.4;write_wave(impulse,signal)
    neutral={'highpass':False,'compressor':False,'warmth_db':0,'presence_db':0,'air_db':0,'reverb':0,'formant_compensation':False}
    latency=[]
    for name,flags in [('noise',{'noise_suppression':True}),('pitch',{'pitch_enabled':True}),('combined',{'noise_suppression':True,'pitch_enabled':True})]:
        output=OUT/f'synthetic-impulse-{name}.wav'
        metadata=render(impulse,output,{**neutral,**flags})
        with wave.open(str(output),'rb') as wav:
            samples=struct.unpack('<'+'h'*wav.getnframes(),wav.readframes(wav.getnframes()))
        observed=max(range(len(samples)),key=lambda i:abs(samples[i]))-4800
        assert abs(observed-metadata['algorithm_latency_samples'])<=1,(name,observed,metadata)
        latency.append({'configuration':name,'reported_samples':metadata['algorithm_latency_samples'],'observed_peak_delay_samples':observed,'milliseconds':observed/48,'scope':'Offline neutral-transpose synthetic impulse; excludes Windows devices and input queue.'})
    generator=random.Random(23)
    signal=[]
    for i in range(48000*4):
        t=i/48000
        x=generator.uniform(-0.01,0.01) if t<3 else 0
        if 1<=t<3:
            for harmonic in range(1,20):
                frequency=harmonic*150
                shape=math.exp(-((frequency-700)/250)**2)+0.5*math.exp(-((frequency-1600)/330)**2)
                x+=0.025*shape*math.sin(2*math.pi*frequency*t)
        signal.append(x)
    before=OUT/'synthetic-vowel-before.wav';write_wave(before,signal)
    preview=render(before,OUT/'synthetic-vowel-effects.wav',{'noise_suppression':True,'noise_suppress_db':-10,'pitch_enabled':True,'pitch_semitones':3,'formant_semitones':-1,'formant_compensation':True,'reverb':0.12})
    test_log=(ROOT/'build/native/Testing/Temporary/LastTest.log').read_text(encoding='utf-8')
    assert 'Test Failed' not in test_log
    (OUT/'native-ctest-output.txt').write_text(test_log,encoding='utf-8')
    report={'ok':True,'date':'2026-11-15','source_verification':verified,'offline_latency':latency,'synthetic_preview':preview,'scope':'Synthetic DSP mechanism checks and C++ allocation audit; not a human speech/singing quality or end-to-end hardware latency qualification.'}
    (OUT/'effects-report.json').write_text(json.dumps(report,ensure_ascii=False,indent=2),encoding='utf-8')
    print(json.dumps(report,ensure_ascii=False))

if __name__=='__main__':
    main()
