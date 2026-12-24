import { t, useLanguage } from './i18n';
import { useCallback, useEffect, useRef, useState } from 'react';
import type { CSSProperties, ReactNode } from 'react';
import { chooseMusic, native, request } from './bridge';
import { defaults, emptyStatus } from './types';
import type { Device, Parameters, Status } from './types';
const presets = [
    { name: "Clean voice", note: "Calls / gaming", values: { warmth_db: 0, presence_db: 1, air_db: 0, reverb: 0, highpass: true, compressor: true, robot: false } },
    { name: "Warm broadcast", note: "Full / intimate", values: { warmth_db: 2.5, presence_db: 1.5, air_db: 1, reverb: 0.07, highpass: true, compressor: true, robot: false } },
    { name: "Clear singing", note: "Detail / space", values: { warmth_db: 1.5, presence_db: 2, air_db: 2.5, reverb: 0.18, highpass: true, compressor: true, robot: false } },
];
const stateText = { stopped: "Audio stopped", preparing: "Connecting devices", running: "Audio running", faulted: "Device connection failed" };
type Page = 'studio' | 'routing' | 'effects';
type IconName = 'studio' | 'routing' | 'effects' | 'mic' | 'headphones' | 'play' | 'pause' | 'folder' | 'power' | 'refresh' | 'check' | 'save' | 'muted';
function Icon({ name, size = 20 }: {
    name: IconName;
    size?: number;
}) {
    const paths: Record<IconName, ReactNode> = {
        studio: <><path d="M5 4v16M12 4v16M19 4v16"/><path d="M2 9h6M9 15h6M16 8h6"/></>,
        routing: <><rect x="3" y="3" width="6" height="6" rx="1"/><rect x="15" y="15" width="6" height="6" rx="1"/><path d="M6 9v9h9M9 6h9v9"/></>,
        effects: <><path d="m12 3 2.3 6.7L21 12l-6.7 2.3L12 21l-2.3-6.7L3 12l6.7-2.3L12 3Z"/></>,
        mic: <><rect x="8" y="3" width="8" height="12" rx="4"/><path d="M5 11v1a7 7 0 0 0 14 0v-1M12 19v3M8 22h8"/></>,
        headphones: <><path d="M4 15v-3a8 8 0 0 1 16 0v3"/><rect x="3" y="12" width="4" height="8" rx="2"/><rect x="17" y="12" width="4" height="8" rx="2"/></>,
        play: <path d="m8 5 11 7-11 7V5Z"/>, pause: <><path d="M8 5v14M16 5v14"/></>,
        folder: <path d="M3 7V5h7l2 3h9v12H3V7Z"/>,
        power: <><path d="M12 2v10M6 5a9 9 0 1 0 12 0"/></>,
        refresh: <><path d="M20 8a8 8 0 1 0 0 8M20 3v5h-5"/></>,
        check: <path d="m5 12 4 4L19 6"/>,
        save: <><path d="M4 3h13l3 3v15H4V3Z"/><path d="M8 3v6h8V3M8 21v-7h8v7"/></>,
        muted: <><path d="m3 3 18 18M8 8v3a4 4 0 0 0 7 3M16 10V7a4 4 0 0 0-6-3M5 11v1a7 7 0 0 0 12 5M12 19v3"/></>,
    };
    return <svg width={size} height={size} viewBox="0 0 24 24" fill="none" stroke="currentColor" strokeWidth="1.7" strokeLinecap="round" strokeLinejoin="round" aria-hidden="true">{paths[name]}</svg>;
}
function Meter({ label, value }: {
    label: string;
    value: number;
}) {
    const percentage = Math.max(0, Math.min(100, (value + 60) / 60 * 100));
    return <div className="meter"><div className="meter-label"><span>{label}</span><span>{value <= -100 ? '−∞' : value.toFixed(1)} <small>dBFS</small></span></div><div className="meter-track" role="meter" aria-label={label} aria-valuemin={-120} aria-valuemax={0} aria-valuenow={value}><i style={{ transform: `scaleX(${percentage / 100})` }}/></div></div>;
}
function Toggle({ checked, onChange, label, detail, disabled = false }: {
    checked: boolean;
    onChange: (value: boolean) => void;
    label: string;
    detail?: string;
    disabled?: boolean;
}) {
    return <label className={`toggle-row ${disabled ? 'disabled' : ''}`}><span><strong>{label}</strong>{detail && <small>{detail}</small>}</span><input type="checkbox" role="switch" checked={checked} onChange={event => onChange(event.target.checked)} disabled={disabled}/><span className="switch" aria-hidden="true"/></label>;
}
function time(seconds: number) { return `${Math.floor(seconds / 60)}:${String(Math.floor(seconds % 60)).padStart(2, '0')}`; }
function safeSaved(): {
    parameters: Parameters;
    capture: string;
    broadcast: string;
    render: string;
} {
    try {
        const saved = JSON.parse(localStorage.getItem('resonvella.session.v1') || '{}');
        const parameters = { ...defaults };
        const ranges = { gain_db: [-24, 24], warmth_db: [-6, 6], presence_db: [-6, 6], air_db: [-6, 6], reverb: [0, 0.35], music_db: [-60, 0], noise_suppress_db: [-40, -6], pitch_semitones: [-12, 12], formant_semitones: [-6, 6] } as const;
        for (const key of Object.keys(ranges) as (keyof typeof ranges)[]) {
            const value = saved?.parameters?.[key];
            if (typeof value === 'number' && Number.isFinite(value))
                parameters[key] = Math.max(ranges[key][0], Math.min(ranges[key][1], value));
        }
        for (const key of ['highpass', 'compressor', 'robot', 'music_loop', 'noise_suppression', 'pitch_enabled', 'formant_compensation', 'broadcast_music'] as const) {
            if (typeof saved?.parameters?.[key] === 'boolean')
                parameters[key] = saved.parameters[key];
        }
        parameters.broadcast_enabled=false;
        return { parameters, broadcast: typeof saved?.broadcast === 'string' ? saved.broadcast : '', capture: typeof saved?.capture === 'string' ? saved.capture : '', render: typeof saved?.render === 'string' ? saved.render : '' };
    }
    catch {
        return { parameters: defaults, capture: '', render: '', broadcast: '' };
    }
}
export default function App() {
    const [language, setLanguage] = useLanguage();
    const saved = useRef(safeSaved());
    const [page, setPage] = useState<Page>('studio');
    const [devices, setDevices] = useState<Device[]>([]);
    const [capture, setCapture] = useState(saved.current.capture);
    const [render, setRender] = useState(saved.current.render);
    const [broadcast, setBroadcast] = useState(saved.current.broadcast);
    const virtualFeeds = devices.filter(device=>device.direction==='render' && device.virtual_peer_id);
    const selectedFeed = virtualFeeds.find(device=>device.id===broadcast);
    const selectedMicrophone = devices.find(device=>device.id===selectedFeed?.virtual_peer_id);
    const [parameters, setParameters] = useState<Parameters>(saved.current.parameters);
    const [status, setStatus] = useState<Status>(emptyStatus);
    const [busy, setBusy] = useState(false);
    const [connected, setConnected] = useState(false);
    const [error, setError] = useState('');
    const [notice, setNotice] = useState('');
    const paramsRef = useRef(parameters);
    const polling = useRef(false);
    const revision = useRef(0);
    const pendingWrites = useRef(0);
    const active = status.state === 'running' || status.state === 'preparing';
    const usable = native && connected;
    const pitchBufferMs = ((parameters.noise_suppression ? status.effect_buffers.combined_samples : status.effect_buffers.pitch_samples) / 48).toFixed(1);
    const selectedPreset = presets.find(preset => Object.entries(preset.values).every(([key, value]) => {
        const current = parameters[key as keyof Parameters];
        return typeof value === 'number' && typeof current === 'number' ? Math.abs(value - current) < 0.0001 : value === current;
    }))?.name || '';
    const refresh = useCallback(async () => {
        if (!native)
            return;
        try {
            const list = await request<Device[]>('devices');
            setDevices(list);
            const current = await request<Status>('status');
            setStatus(current);
            setConnected(true);
            setError('');
            // Preserve an explicitly selected unavailable device instead of silently switching it.
            setCapture(previous => previous || list.find(d => d.direction === 'capture' && d.is_default)?.id || '');
            setRender(previous => previous || list.find(d => d.direction === 'render' && d.is_default)?.id || '');
        }
        catch (e) {
            setConnected(false);
            setError(String(e));
        }
    }, []);
    useEffect(() => {
        let cancelled = false;
        async function initialize() {
            await refresh();
            if (native && !cancelled) {
                try {
                    const result = await request<Status>('parameters', saved.current.parameters);
                    if (!cancelled)
                        setStatus(result);
                }
                catch (e) {
                    if (!cancelled)
                        setError(String(e));
                }
            }
        }
        void initialize();
        return () => { cancelled = true; };
    }, [refresh]);
    useEffect(() => {
        if (!usable)
            return;
        const interval = window.setInterval(async () => {
            if (polling.current || document.hidden)
                return;
            polling.current = true;
            try {
                const snapshot = await request<Status>('status');
                setStatus(snapshot);
                if (pendingWrites.current === 0) {
                    paramsRef.current = snapshot.parameters;
                    setParameters(snapshot.parameters);
                }
            }
            catch (e) {
                setConnected(false);
                setError(String(e));
            }
            finally {
                polling.current = false;
            }
        }, 150);
        return () => window.clearInterval(interval);
    }, [usable]);
    useEffect(() => {
        if (!notice)
            return;
        const timer = window.setTimeout(() => setNotice(''), 3500);
        return () => window.clearTimeout(timer);
    }, [notice]);
    async function change(patch: Partial<Parameters>) {
        const next = { ...paramsRef.current, ...patch };
        paramsRef.current = next;
        setParameters(next);
        if (!usable)
            return;
        const changeRevision = ++revision.current;
        pendingWrites.current += 1;
        try {
            const result = await request<Status>('parameters', patch);
            if (changeRevision === revision.current) {
                setStatus(result);
                paramsRef.current = result.parameters;
                setParameters(result.parameters);
            }
            setError('');
        }
        catch (e) {
            setError(String(e));
        }
        finally {
            pendingWrites.current -= 1;
        }
    }
    async function action(method: string, params: object = {}) {
        setBusy(true);
        setError('');
        try {
            const next = await request<Status>(method, params);
            setStatus(next);
            setParameters(next.parameters);
            paramsRef.current = next.parameters;
        }
        catch (e) {
            setError(String(e));
        }
        finally {
            setBusy(false);
        }
    }
    async function loadMusic() {
        try {
            const path = await chooseMusic();
            if (path)
                await action('load_music', { path });
        }
        catch (e) {
            setError(String(e));
        }
    }
    function save() {
        try {
            localStorage.setItem('resonvella.session.v1', JSON.stringify({ parameters: paramsRef.current, capture, render, broadcast }));
            setNotice(t("Settings saved. Voice will restore muted."));
        }
        catch {
            setError(t("Could not save settings. Check write access to the app data folder."));
        }
    }
    function deviceSelect(direction: 'capture' | 'render', value: string, set: (s: string) => void, label: string) {
        const list = devices.filter(d => d.direction === direction);
        return <label className="device-select"><span>{label}</span><select aria-label={label} value={value} onChange={e => set(e.target.value)} disabled={!usable || active || busy}><option value="">{usable ? t("No available device") : t("Waiting for desktop engine")}</option>{value && !list.some(d => d.id === value) && <option value={value}>{t("Selected device unavailable")}</option>}{list.map(d => <option key={d.id} value={d.id}>{d.name}{d.is_default ? t(" \u00B7 Default") : ''}</option>)}</select></label>;
    }
    const titles: Record<Page, [
        string,
        string
    ]> = { studio: [t("Stream & sing"), t("Shape your voice. Balance your mix.")], routing: [t("Routing & devices"), t("Choose your input, monitor and streaming destination.")], effects: [t("Voice & effects"), t("Pitch, timbre and expression in one voice chain.")] };
    return <div className="app-shell">
    <aside className="sidebar">
      <div className="brand"><svg viewBox="0 0 32 36" width="30" height="34" fill="none" aria-hidden="true"><path d="M5 29V7h10c13 0 14 15 1 16H5m11 0 10 7" stroke="currentColor" strokeWidth="3"/><path d="m6 16 6 10 9-17" stroke="#df9b7b" strokeWidth="2"/></svg><span>Resonvella</span></div>
      <p className="sidebar-caption">{t("Your audio studio")}</p>
      <nav aria-label={t("Main navigation")}>{([['studio', t("Studio")], ['routing', t("Routing & devices")], ['effects', t("Voice & effects")]] as [
        Page,
        string
    ][]).map(([id, label]) => <button key={id} className={page === id ? 'nav-item active' : 'nav-item'} aria-current={page === id ? 'page' : undefined} onClick={() => setPage(id)}><Icon name={id}/>{label}</button>)}</nav>
      <div className="sidebar-bottom"><div className="local-mark"><span />{t("Local processing")}</div><p>{t("Your audio stays on your device.")}</p><span className="version">{t("Development preview 0.3.0")}</span></div>
    </aside>
    <main>
      <header className="page-header"><div><h1>{titles[page][0]}</h1><p>{titles[page][1]}</p></div><div className="header-actions"><label className="language-control"><span>{t("Language")}</span><select aria-label="Language" value={language} onChange={event => setLanguage(event.target.value === "zh-CN" ? "zh-CN" : "en")}><option value="en">English</option><option value="zh-CN">简体中文</option></select></label><span className={`engine-state ${status.state}`}><i />{usable ? t(stateText[status.state]) : native ? t("Engine disconnected") : t("UI preview")}</span><button className={active ? 'button stop' : 'button primary'} disabled={!usable || busy || (!active && (!capture || !render))} onClick={() => void action(active ? 'stop' : 'start', { capture_id: capture, render_id: render, monitor: parameters.monitor, broadcast_id: broadcast })}><Icon name="power" size={17}/>{active ? t("Stop audio") : t("Start audio")}</button></div></header>
      {!native && <div className="preview-banner" role="status">{t("Browser preview. Open the Resonvella desktop app to process audio.")}</div>}
      {(error || status.error) && <div className="error-banner" role="alert"><span>{error || status.error}</span><button onClick={() => void refresh()}>{t("Reconnect")}</button></div>}
      <div className="device-bar">{deviceSelect('capture', capture, setCapture, t("Microphone input"))}<span className="device-separator" aria-hidden="true">→</span>{deviceSelect('render', render, setRender, t("Monitor output"))}<button className="icon-button" aria-label={t("Refresh audio devices")} disabled={!native || busy} onClick={() => void refresh()}><Icon name="refresh"/></button></div>
      {(page === 'studio' || page === 'routing') && <section className="broadcast-panel" aria-labelledby="broadcast-title"><div className="broadcast-heading"><div><h2 id="broadcast-title">{t('Virtual microphone')}</h2><p>{t('Send processed voice to streaming software independently of your headphones.')}</p></div><Toggle label={t('Broadcast send')} checked={parameters.broadcast_enabled} disabled={!usable || !selectedFeed || busy} onChange={value=>void change({broadcast_enabled:value})}/></div><div className="broadcast-controls"><label className="device-select"><span>{t('Virtual cable input')}</span><select aria-label={t('Virtual microphone output')} value={broadcast} disabled={!usable || active || busy} onChange={event=>setBroadcast(event.target.value)}><option value="">{t('No virtual cable selected')}</option>{broadcast&&!selectedFeed&&<option value={broadcast}>{t('Selected device unavailable')}</option>}{virtualFeeds.map(device=><option key={device.id} value={device.id}>{device.name}</option>)}</select></label><Toggle label={t('Include music')} checked={parameters.broadcast_music} onChange={value=>void change({broadcast_music:value})}/></div>{selectedMicrophone?<p className="broadcast-instruction">{t('In your streaming app, select:')} <strong>{selectedMicrophone.name}</strong></p>:<p className="broadcast-instruction">{virtualFeeds.length?t('Select a virtual cable to see which microphone to choose in your streaming app.'):t('No supported virtual microphone is installed. Install a compatible virtual cable or a qualified Resonvella driver, then refresh devices.')}</p>}<Meter label={t('Broadcast level')} value={status.meters.broadcast_db}/><p className="detail-note">{t('Cable pairing is a name-based suggestion. Confirm the actual recording device with a loopback test before streaming.')}</p></section>}
      {page === 'studio' && <>
        <div className="studio-grid">
          <section className="beauty-panel" aria-labelledby="beauty-title"><div className="section-title"><div><h2 id="beauty-title">{t("Voice enhancement")}</h2><p>{t("Start with a preset. Make it your own.")}</p></div><button className="text-button" onClick={save}><Icon name="save" size={16}/>{t("Save settings")}</button></div>
            <div className="preset-group" role="group" aria-label={t("Voice presets")}>{presets.map(preset => <button key={t(preset.name)} className={`preset ${selectedPreset === preset.name ? 'selected' : ''}`} aria-pressed={selectedPreset === preset.name} onClick={() => void change(preset.values)}><strong>{t(preset.name)}</strong><span>{t(preset.note)}</span>{selectedPreset === preset.name && <Icon name="check" size={15}/>}</button>)}</div>
            <div className="tone-controls">{([
                ['warmth_db', t("Warmth"), t("180 Hz \u00B7 Body"), -6, 6, 0.5, 'dB'],
                ['presence_db', t("Presence"), t("3.2 kHz \u00B7 Definition"), -6, 6, 0.5, 'dB'],
                ['air_db', t("Air"), t("9 kHz \u00B7 Brightness"), -6, 6, 0.5, 'dB'],
                ['reverb', t("Space"), t("Reverb mix"), 0, 0.35, 0.01, '%'],
            ] as const).map(([key, label, description, min, max, step, unit]) => {
                const value = parameters[key];
                return <div className="tone-row" key={key}><label htmlFor={key}><strong>{label}</strong><span>{description}</span></label><input id={key} type="range" min={min} max={max} step={step} value={value} onChange={e => void change({ [key]: Number(e.target.value) })} style={{ '--fill': `${(value - min) / (max - min) * 100}%` } as CSSProperties}/><output htmlFor={key}>{unit === '%' ? Math.round(value * 100) : `${value > 0 ? '+' : ''}${value.toFixed(1)}`}<small>{unit}</small></output></div>;
            })}</div>
            <div className="noise-setting"><Toggle label={t("Noise suppression")} detail={active ? t("Stop audio to switch") : t("Optional. Try light suppression for singing.")} checked={parameters.noise_suppression} disabled={active || busy} onChange={value => void change({ noise_suppression: value })}/><label className="noise-strength"><span>{t("Suppression")}</span><select aria-label={t("Noise suppression amount")} value={parameters.noise_suppress_db} disabled={!parameters.noise_suppression} onChange={event => void change({ noise_suppress_db: Number(event.target.value) })}><option value={-10}>{t("Light \u00B7 Singing")}</option><option value={-18}>{t("Medium \u00B7 Streaming")}</option><option value={-30}>{t("Strong \u00B7 Calls")}</option>{![-10, -18, -30].includes(parameters.noise_suppress_db) && <option value={parameters.noise_suppress_db}>{t("Custom")}{parameters.noise_suppress_db} dB</option>}</select></label></div>
            <div className="processing-toggles"><Toggle label={t("Low cut")} detail={t("80 Hz \u00B7 Reduce rumble")} checked={parameters.highpass} onChange={value => void change({ highpass: value })}/><Toggle label={t("Compressor")} detail={t("3:1 \u00B7 Control dynamics")} checked={parameters.compressor} onChange={value => void change({ compressor: value })}/></div>
            <div className="signal-chain" aria-label={t("Voice processing order")}><span>{parameters.noise_suppression ? t("Denoise") : t("Microphone")}</span><i />{parameters.pitch_enabled && <><span>{t("Pitch")}</span><i /></>}<span>{t("Low cut / EQ")}</span><i /><span>{t("Compress")}</span><i /><span>{t("Reverb")}</span><i /><strong>{t("Voice")}</strong></div>
            <button className="text-button pitch-shortcut" onClick={() => setPage('effects')}>{t("Pitch & formants")}<span>{parameters.pitch_enabled ? "" + (parameters.pitch_semitones > 0 ? '+' : '') + "" + parameters.pitch_semitones + t(" semitones") : t("Off")} →</span></button>
          </section>
          <section className="mixer-panel" aria-labelledby="mixer-title"><div className="section-title"><h2 id="mixer-title">{t("Mixer")}</h2><span className="small-label">{t("48 kHz / Stereo")}</span></div><div className="channel-strips">
            <div className="channel-strip"><div className="channel-name"><Icon name="mic"/><strong>{t("Voice")}</strong></div><output htmlFor="voice-gain">{parameters.gain_db > 0 ? '+' : ''}{parameters.gain_db.toFixed(1)} <small>dB</small></output><div className="fader-wrap"><div className="fader-ticks" aria-hidden="true"><span>+24</span><span>0</span><span>−24</span></div><input id="voice-gain" aria-label={t("Voice gain")} className="fader" type="range" min={-24} max={24} step={0.5} value={parameters.gain_db} onChange={e => void change({ gain_db: Number(e.target.value) })}/><div className="vertical-meter" aria-label={t("Processed voice level")}><i style={{ transform: `scaleY(${Math.max(0, Math.min(1, (status.meters.voice_db + 60) / 60))})` }}/></div></div><button className={`channel-button ${parameters.muted ? 'is-muted' : ''}`} aria-pressed={parameters.muted} disabled={!usable} onClick={() => void change({ muted: !parameters.muted })}><Icon name={parameters.muted ? 'muted' : 'mic'} size={16}/>{parameters.muted ? t("Voice muted") : t("Voice on")}</button></div>
            <div className="channel-strip music-strip"><div className="channel-name"><Icon name="play"/><strong>{t("Music")}</strong></div><output htmlFor="music-gain">{parameters.music_db.toFixed(1)} <small>dB</small></output><div className="fader-wrap"><div className="fader-ticks" aria-hidden="true"><span>0</span><span>−30</span><span>−60</span></div><input id="music-gain" aria-label={t("Music gain")} className="fader" type="range" min={-60} max={0} step={0.5} value={parameters.music_db} onChange={e => void change({ music_db: Number(e.target.value) })}/><div className="music-indicator"><span className={status.music.playing ? 'playing' : ''}/><small>{status.music.playing ? t("Playing") : t("Stopped")}</small></div></div><button className="channel-button" disabled={!usable || !status.music.path || !active || busy} onClick={() => void action('music_transport', { playing: !status.music.playing, loop: parameters.music_loop })}><Icon name={status.music.playing ? 'pause' : 'play'} size={16}/>{status.music.playing ? t("Pause music") : t("Play music")}</button></div>
          </div><div className="master-output"><Meter label={t("Microphone input")} value={status.meters.input_db}/><Meter label={t("Processed voice")} value={status.meters.voice_db}/><Meter label={t("Monitor level")} value={status.meters.output_db}/><button className={`listen-button ${parameters.monitor ? 'listening' : ''}`} disabled={!usable} aria-pressed={parameters.monitor} onClick={() => void change({ monitor: !parameters.monitor })}><Icon name="headphones" size={18}/>{parameters.monitor ? t("Monitoring on") : t("Enable monitoring")}<span>{parameters.monitor ? 'ON' : 'OFF'}</span></button></div></section>
        </div>
        <section className="accompaniment" aria-labelledby="music-title"><div className="music-file"><div className="file-icon"><Icon name="folder" size={24}/></div><div><h2 id="music-title">{status.music.path ? status.music.path.split(/[\\/]/).pop() : t("Add accompaniment")}</h2><p>{status.music.path ? `${time(status.music.position_seconds)} / ${time(status.music.duration_seconds)}` : t("WAV \u00B7 Mono / stereo \u00B7 Up to 5 minutes")}</p></div></div><div className="music-controls"><label className="loop-control"><input type="checkbox" checked={parameters.music_loop} onChange={e => void change({ music_loop: e.target.checked })}/>{t("Loop")}</label><button className="button secondary" disabled={!usable || active || busy} title={active ? t("Stop audio to replace music") : undefined} onClick={() => void loadMusic()}><Icon name="folder" size={16}/>{status.music.path ? t("Replace music") : t("Choose WAV")}</button></div></section>
        <div className="studio-footer"><span><Icon name="headphones" size={15}/>{t("Use headphones when monitoring to avoid feedback.")}</span><button className="text-button" onClick={() => setPage('routing')}>{t("View routing")}<span aria-hidden="true">→</span></button></div>
      </>}
      {page === 'routing' && <section className="details-panel"><div className="section-title"><div><h2>{t("Current audio path")}</h2><p>{t("The monitor mix and broadcast send have separate output controls.")}</p></div></div><div className="route-diagram"><div><Icon name="mic"/><strong>{t("Microphone")}</strong><small>{t("Mono capture")}</small></div><span>→</span><div><Icon name="effects"/><strong>{t("Voice enhancement")}</strong><small>{t("EQ / Dynamics / Reverb")}</small></div><span>→</span><div><Icon name="studio"/><strong>{t("Main mix")}</strong><small>{t("Voice + WAV music")}</small></div><span>→</span><div><Icon name="headphones"/><strong>{t("Headphone monitor")}</strong><small>{parameters.monitor ? t("On") : t("Off")}</small></div></div><div className="capability-notice"><strong>{t("Resonvella driver: in development")}</strong><p>{t("Select an installed virtual cable above to feed streaming software. The native Resonvella driver has not been installed or qualified.")}</p></div><h3>{t("Engine diagnostics")}</h3><dl className="diagnostics"><div><dt>{t("Capture buffer")}</dt><dd>{status.metrics.capture_buffer_frames} {t("frames")}</dd></div><div><dt>{t("Render buffer")}</dt><dd>{status.metrics.render_buffer_frames} {t("frames")}</dd></div><div><dt>{t("Input queue")}</dt><dd>{status.metrics.queued_frames} {t("frames")}</dd></div><div><dt>{t("Underrun frames")}</dt><dd>{status.metrics.underrun_frames}</dd></div><div><dt>{t("Overflow events")}</dt><dd>{status.metrics.overflow_events}</dd></div><div><dt>{t("Discontinuities")}</dt><dd>{status.metrics.discontinuities}</dd></div><div><dt>{t("Audio processed")}</dt><dd>{time(status.metrics.processed_frames / 48000)}</dd></div><div><dt>{t("Drift correction")}</dt><dd>{status.metrics.drift_correction_ppm.toFixed(0)} ppm</dd></div><div><dt>{t("Algorithm buffering")}</dt><dd>{status.metrics.algorithm_latency_samples < 0 ? t("Shown after start") : `${(status.metrics.algorithm_latency_samples / 48).toFixed(1)} ms`}</dd></div><div><dt>{t("Peak render processing")}</dt><dd>{(status.metrics.processing_peak_us / 1000).toFixed(2)} ms</dd></div></dl><p className="detail-note">{t("Buffer and queue values come from the engine. End-to-end latency requires a separate loopback measurement.")}</p></section>}
      {page === 'effects' && <section className="details-panel"><div className="section-title"><div><h2>{t("Voice effects")}</h2><p>{t("Choose a processor, then shape its sound.")}</p></div></div><div className="pitch-section"><div className="pitch-heading"><div><h3>{t("Pitch & formants")}</h3><p>{t("Shift pitch and shape vocal timbre independently.")}</p></div><Toggle label={t("Pitch processing")} detail={active ? t("Stop audio to switch") : t("Optional")} checked={parameters.pitch_enabled} disabled={active || busy} onChange={value => void change({ pitch_enabled: value })}/></div><div className="pitch-sliders">{([
                ['pitch_semitones', t("Pitch semitones"), t("\u221212: octave down. +12: octave up."), -12, 12],
                ['formant_semitones', t("Formant semitones"), t("Lower for depth, higher for brightness."), -6, 6],
            ] as const).map(([key, label, description, min, max]) => <div className="tone-row" key={key}><label htmlFor={key}><strong>{label}</strong><span>{description}</span></label><input id={key} aria-label={label} type="range" min={min} max={max} step={0.5} disabled={!parameters.pitch_enabled} value={parameters[key]} onChange={event => void change({ [key]: Number(event.target.value) })} style={{ '--fill': `${(parameters[key] - min) / (max - min) * 100}%` } as CSSProperties}/><output htmlFor={key}>{parameters[key] > 0 ? '+' : ''}{parameters[key].toFixed(1)}<small>{t("semitones")}</small></output></div>)}</div><div className="pitch-bottom"><Toggle label={t("Formant compensation")} detail={t("Reduce timbre changes caused by pitch shifting.")} checked={parameters.formant_compensation} disabled={!parameters.pitch_enabled} onChange={value => void change({ formant_compensation: value })}/><p>{t("Pitch processing buffers about")} {pitchBufferMs} {t("ms. Disable pitch for a more immediate monitor.")}</p></div></div><div className="effect-live"><div><h3>{t("Robot")}</h3><p>{t("70 Hz ring modulation with your current enhancement and reverb.")}</p></div><Toggle label={t("Robot effect")} checked={parameters.robot} onChange={value => void change({ robot: value })}/></div><table className="roadmap-table"><caption>{t("Coming next")}</caption><thead><tr><th scope="col">{t("Capability")}</th><th scope="col">{t("Purpose")}</th><th scope="col">{t("Status")}</th></tr></thead><tbody><tr><th scope="row">{t("Native virtual driver")}</th><td>{t("Provide a Resonvella microphone to streaming, calls and games.")}</td><td>{t("Planned")}</td></tr><tr><th scope="row">{t("Neural denoising")}</th><td>{t("Add models with verified redistribution terms.")}</td><td>{t("Planned")}</td></tr><tr><th scope="row">{t("Automatic pitch correction")}</th><td>{t("Detect sung pitch and correct it to a scale.")}</td><td>{t("Planned")}</td></tr><tr><th scope="row">{t("Neural voice conversion")}</th><td>{t("Run reviewed voice models in a separate process.")}</td><td>{t("Planned")}</td></tr><tr><th scope="row">{t("App audio / Buses")}</th><td>{t("Manage streaming sends and monitoring separately.")}</td><td>{t("Planned")}</td></tr></tbody></table></section>}
      <footer className="status-bar"><span><i className={usable ? 'connected' : ''}/>{usable ? t("Native engine connected") : t("Native engine disconnected")}</span><span>48,000 Hz <b>/</b>{t("Local processing")}<b>/</b> {parameters.muted ? t("Voice muted") : t("Voice on")}</span><span>{t("Closing this preview stops audio")}</span></footer>
    </main>
    {notice && <div className="toast" role="status"><Icon name="check" size={17}/>{notice}</div>}
  </div>;
}
