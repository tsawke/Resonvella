"""Protocol, offline WAV and optionally silent hardware checks. No recording is saved."""
from pathlib import Path
import argparse
import json
import math
import struct
import subprocess
import time
import wave

ROOT = Path(__file__).resolve().parents[1]
OUT = ROOT / 'work/verification'
OUT.mkdir(parents=True, exist_ok=True)
EXE = ROOT / 'build/native/engine/Release/resonvella-engine.exe'

def main():
    parser = argparse.ArgumentParser()
    parser.add_argument('--hardware', action='store_true')
    args = parser.parse_args()
    process = subprocess.Popen([str(EXE), '--serve'], stdin=subprocess.PIPE, stdout=subprocess.PIPE, stderr=subprocess.PIPE, text=True, encoding='utf-8')
    results = []
    sequence = 0

    def request(method, params=None, expect=True):
        nonlocal sequence
        sequence += 1
        message = {'id': sequence, 'method': method, 'params': params or {}}
        process.stdin.write(json.dumps(message, ensure_ascii=False) + '\n')
        process.stdin.flush()
        response = json.loads(process.stdout.readline())
        assert response['id'] == sequence, response
        assert response['ok'] is expect, response
        return response.get('result') if expect else response

    try:
        initial = request('status')
        assert initial['state'] == 'stopped'
        assert initial['parameters']['muted'] is True and initial['parameters']['monitor'] is False
        assert initial['capabilities']['virtual_driver'] is False
        results.append('Stopped, muted, monitor off; capabilities report actual implementation')

        request('parameters', {'gain_db': 3, 'warmth_db': 2, 'reverb': 0.18})
        request('parameters', {'gain_db': 12, 'reverb': 0.9}, False)
        current = request('status')
        assert current['parameters']['gain_db'] == 3, 'Invalid update partially committed'
        request('parameters', {'gain_db': 'bad'}, False)
        request('parameters', {'hidden_parameter': True}, False)
        request('unknown-method', {}, False)
        results.append('Invalid types, unknown methods and out-of-range updates rejected atomically')
        request('parameters', {'pitch_semitones': 13}, False)
        request('parameters', {'noise_suppress_db': -80}, False)
        request('parameters', {'pitch_enabled': 'true'}, False)
        configured = request('parameters', {'noise_suppression': True, 'pitch_enabled': True, 'pitch_semitones': 7, 'formant_semitones': -2})
        assert configured['capabilities']['noise_suppression'] and configured['capabilities']['pitch_shift']
        assert configured['parameters']['formant_semitones'] == -2
        results.append('Noise/pitch/formant controls validated; SpeexDSP and pitch capabilities available')

        fixture = OUT / 'synthetic-accompaniment-44100.wav'
        with wave.open(str(fixture), 'wb') as wav:
            wav.setparams((2, 2, 44100, 0, 'NONE', 'not compressed'))
            wav.writeframes(b''.join(struct.pack('<hh', int(math.sin(i * 2 * math.pi * 440 / 44100) * 6000), 0) for i in range(44100)))
        loaded = request('load_music', {'path': str(fixture)})
        assert abs(loaded['music']['duration_seconds'] - 1) < 0.001
        malformed = OUT / 'truncated.wav'
        malformed.write_bytes(b'RIFF\0\0\0\0WAVE')
        request('load_music', {'path': str(malformed)}, False)
        assert request('status')['music']['path'] == str(fixture)
        results.append('44.1 kHz accompaniment converted to 48 kHz; malformed WAV rejected')

        devices = request('devices')
        assert isinstance(devices, list)
        (OUT / 'devices.json').write_text(json.dumps(devices, ensure_ascii=False, indent=2), encoding='utf-8')
        results.append(f'Enumerated {len(devices)} active Windows endpoints')
        capture = next(d for d in devices if d['direction'] == 'capture' and d['is_default'])
        render = next(d for d in devices if d['direction'] == 'render' and d['is_default'])
        request('parameters', {'broadcast_enabled': 'yes'}, False)
        request('parameters', {'broadcast_enabled': True})
        request('start', {'capture_id': capture['id'], 'render_id': render['id']}, False)
        request('parameters', {'broadcast_enabled': False})
        request('start', {'capture_id': capture['id'], 'render_id': render['id'], 'broadcast_id': render['id']}, False)
        request('start', {'capture_id': capture['id'], 'render_id': render['id'], 'broadcast_id': 'missing-endpoint'}, False)
        results.append('Broadcast types, missing target, duplicate monitor target and unavailable target rejected')
        request('start', {'capture_id': 'missing-endpoint', 'render_id': 'missing-endpoint'})
        deadline = time.monotonic() + 3
        while time.monotonic() < deadline:
            state = request('status')
            if state['state'] == 'faulted':
                break
            time.sleep(0.05)
        assert state['state'] == 'faulted' and state['parameters']['muted'] is True
        assert request('stop')['state'] == 'stopped'
        results.append('Missing endpoint fails muted; stop recovers the control state')

        hardware = None
        if args.hardware:
            capture = next(d for d in devices if d['direction'] == 'capture' and d['is_default'])
            render = next(d for d in devices if d['direction'] == 'render' and d['is_default'])
            request('start', {'capture_id': capture['id'], 'render_id': render['id'], 'monitor': False})
            deadline = time.monotonic() + 5
            while time.monotonic() < deadline:
                hardware = request('status')
                if hardware['state'] == 'faulted':
                    raise AssertionError(hardware['error'])
                if hardware['state'] == 'running' and hardware['metrics']['processed_frames'] > 48000 * 2:
                    break
                time.sleep(0.1)
            assert hardware['state'] == 'running' and hardware['metrics']['processed_frames'] > 96000, hardware
            assert hardware['meters']['voice_db'] == -120 and hardware['meters']['output_db'] == -120
            assert hardware['parameters']['muted'] is True and hardware['parameters']['monitor'] is False
            assert hardware['metrics']['algorithm_latency_samples'] == 5312
            request('parameters', {'gain_db': 19, 'pitch_enabled': False}, False)
            assert request('status')['parameters']['gain_db'] == 3
            request('parameters', {'pitch_semitones': -4, 'noise_suppress_db': -20})
            results.append('Both effects ran in real WASAPI; active topology change rejected without partial gain update')
            request('music_transport', {'playing': True, 'loop': False})
            deadline = time.monotonic() + 3
            while time.monotonic() < deadline:
                music = request('status')['music']
                if not music['playing']:
                    break
                time.sleep(0.05)
            assert not music['playing'] and music['position_seconds'] >= 1
            request('music_transport', {'playing': True, 'loop': False})
            time.sleep(0.15)
            replay = request('status')['music']
            assert replay['playing'] and 0 < replay['position_seconds'] < 1, replay
            stopped = request('stop')
            assert stopped['state'] == 'stopped'
            results.append('Real WASAPI capture/render ran for over two seconds, voice muted and monitor silent; no recording')
            results.append('WAV non-loop playback reaches EOF and restarts from the beginning on play')
            second = next((d for d in devices if d['direction']=='render' and d['id']!=render['id']), None)
            if second:
                request('start', {'capture_id': capture['id'], 'render_id': render['id'], 'broadcast_id': second['id'], 'monitor': False})
                deadline = time.monotonic() + 5
                while time.monotonic() < deadline:
                    broadcast = request('status')
                    assert broadcast['state'] != 'faulted', broadcast
                    if broadcast['state']=='running' and broadcast['metrics']['processed_frames']>48000: break
                    time.sleep(0.1)
                assert broadcast['broadcast']['state']=='running', broadcast
                assert broadcast['meters']['broadcast_db']==-120
                assert broadcast['parameters']['broadcast_enabled'] is False
                (OUT/'phase3').mkdir(exist_ok=True)
                (OUT/'phase3/silent-second-output.json').write_text(json.dumps({'snapshot':broadcast,'scope':'Silent independent render on a second physical output only; no virtual microphone installed or loopback qualification.'},ensure_ascii=False,indent=2),encoding='utf-8')
                request('stop')
                results.append('Independent second physical render ran silently; broadcast disabled, no virtual microphone E2E claim')
        request('shutdown')
        process.wait(timeout=5)
        assert process.returncode == 0
        report = {'ok': True, 'checks': results, 'hardware_requested': args.hardware, 'hardware_snapshot': hardware, 'scope': 'Protocol/DSP/WAV and brief silent physical-endpoint smoke check. No listening quality, long-run stability, virtual driver or end-to-end latency qualification.'}
        (OUT / 'engine-report.json').write_text(json.dumps(report, ensure_ascii=False, indent=2), encoding='utf-8')
        print(json.dumps({'ok': True, 'checks': results}, ensure_ascii=False))
    finally:
        if process.poll() is None:
            process.kill()
            process.wait()

if __name__ == '__main__':
    main()
