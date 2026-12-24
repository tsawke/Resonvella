import { invoke } from '@tauri-apps/api/core';
import { t } from './i18n';
export const native = '__TAURI_INTERNALS__' in window;
export async function request<T>(method: string, params: object = {}): Promise<T> {
  if (!native) throw new Error(t('Open the Resonvella desktop app to connect the audio engine.'));
  return invoke<T>('engine_request', { method, params });
}
export async function chooseMusic(): Promise<string | null> {
  const { open } = await import('@tauri-apps/plugin-dialog');
  const path = await open({ multiple: false, directory: false, title: t('Choose WAV accompaniment'), filters: [{ name: 'WAV', extensions: ['wav'] }] });
  return typeof path === 'string' ? path : null;
}
