export interface Device { id: string; name: string; direction: 'capture' | 'render'; is_default: boolean; virtual_peer_id?: string }
export interface Parameters { gain_db: number; warmth_db: number; presence_db: number; air_db: number; reverb: number; music_db: number; muted: boolean; highpass: boolean; compressor: boolean; robot: boolean; monitor: boolean; music_loop: boolean; noise_suppression: boolean; noise_suppress_db: number; pitch_enabled: boolean; pitch_semitones: number; formant_semitones: number; formant_compensation: boolean; broadcast_enabled: boolean; broadcast_music: boolean }
export interface Status {
  protocol_version: number; version: string; state: 'stopped' | 'preparing' | 'running' | 'faulted'; error: string;
  capture_id: string; render_id: string; sample_rate: number; channels: number; parameters: Parameters;
  meters: { input_db: number; voice_db: number; output_db: number; broadcast_db: number };
  metrics: { processed_frames: number; underrun_frames: number; overflow_events: number; discontinuities: number; queued_frames: number; capture_buffer_frames: number; render_buffer_frames: number; drift_correction_ppm: number; algorithm_latency_samples: number; processing_peak_us: number };
  music: { path: string; duration_seconds: number; position_seconds: number; playing: boolean; loop: boolean };
  capabilities: Record<string, boolean>;
  broadcast: { render_id: string; state: string; underrun_frames: number; overflow_frames: number };
  effect_buffers: { noise_samples: number; pitch_samples: number; combined_samples: number };
}
export const defaults: Parameters = { gain_db: 0, warmth_db: 1.5, presence_db: 2, air_db: 1, reverb: 0.12, music_db: -12, muted: true, highpass: true, compressor: true, robot: false, monitor: false, music_loop: true, noise_suppression: false, noise_suppress_db: -18, pitch_enabled: false, pitch_semitones: 0, formant_semitones: 0, formant_compensation: true, broadcast_enabled: false, broadcast_music: false };
export const emptyStatus: Status = {
  protocol_version: 1, version: '0.3.0', state: 'stopped', error: '', capture_id: '', render_id: '', sample_rate: 48000, channels: 2, parameters: defaults,
  meters: { input_db: -120, voice_db: -120, output_db: -120, broadcast_db: -120 },
  metrics: { processed_frames: 0, underrun_frames: 0, overflow_events: 0, discontinuities: 0, queued_frames: 0, capture_buffer_frames: 0, render_buffer_frames: 0, drift_correction_ppm: 0, algorithm_latency_samples: -1, processing_peak_us: 0 },
  music: { path: '', duration_seconds: 0, position_seconds: 0, playing: false, loop: true }, capabilities: {},
  effect_buffers: { noise_samples: 960, pitch_samples: 4832, combined_samples: 5312 },
  broadcast: {render_id:'',state:'stopped',underrun_frames:0,overflow_frames:0},
};
