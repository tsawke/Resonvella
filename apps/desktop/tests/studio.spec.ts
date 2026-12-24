import { expect, test } from '@playwright/test';
import { spawn } from 'node:child_process';
import { createInterface } from 'node:readline';
import path from 'node:path';
import fs from 'node:fs';

const root = path.resolve(process.cwd(), '../..');
const review = path.join(root, '.impeccable/review');
fs.mkdirSync(review, { recursive: true });
test.use({locale:'zh-CN'});

test('browser preview shows capability boundaries and responsive navigation', async ({ page }) => {
  await page.addInitScript(() => localStorage.setItem('resonvella.language.v1','zh-CN'));
  const errors: string[] = [];page.on('pageerror', error => errors.push(error.message));
  await page.goto('http://127.0.0.1:1420');
  await expect(page.getByRole('heading', { name: '直播与唱歌' })).toBeVisible();
  await expect(page.getByRole('button', { name: '启动音频' })).toBeDisabled();
  await expect(page.getByText('浏览器界面预览', { exact: false })).toBeVisible();
  await page.getByRole('button', { name: '清透演唱' }).click();
  await expect(page.getByRole('slider', { name: /空间/ })).toHaveValue('0.18');
  await page.screenshot({ path: path.join(review, 'desktop.png'), fullPage: true });
  await page.getByRole('button', { name: '变声与扩展', exact: true }).click();
  await expect(page.getByRole('rowheader', { name: '模型变声' })).toBeVisible();
  await page.getByRole('button', { name: '路由与设备', exact: true }).click();
  await expect(page.getByText('虚拟声卡：开发中', { exact: true })).toBeVisible();
  await page.getByRole('button', { name: '工作台', exact: true }).click();
  await page.setViewportSize({ width: 390, height: 844 });
  await page.screenshot({ path: path.join(review, 'mobile.png'), fullPage: true });
  expect(await page.evaluate(() => document.documentElement.scrollWidth <= innerWidth)).toBe(true);
  expect(errors).toEqual([]);
});

test('native protocol adapter drives real engine parameters and preserves safe restore', async ({ page }) => {
  await page.addInitScript(() => localStorage.setItem('resonvella.language.v1','zh-CN'));
  const engine = spawn(path.join(root, 'build/native/engine/Release/resonvella-engine.exe'), ['--serve'], { stdio: ['pipe','pipe','pipe'] });
  let sequence = 0;
  const pending = new Map<number, { resolve: (value: unknown) => void; reject: (error: Error) => void }>();
  const reader = createInterface({ input: engine.stdout });
  reader.on('line', line => { const message = JSON.parse(line);const item = pending.get(message.id);if(item){pending.delete(message.id);if(message.ok)item.resolve(message.result);else item.reject(new Error(message.error));} });
  const command = (method: string, params: object = {}): Promise<any> => new Promise((resolve, reject) => { const id = ++sequence;pending.set(id,{resolve,reject});engine.stdin.write(JSON.stringify({id,method,params})+'\n'); });
  try {
    await page.exposeFunction('__resonvellaTestInvoke', async (name: string, args: {method:string;params:object}) => { if(name!=='engine_request')throw new Error('Unexpected test IPC command');return command(args.method,args.params); });
    await page.addInitScript(() => { (window as any).__TAURI_INTERNALS__ = { invoke: (name: string,args: unknown) => (window as any).__resonvellaTestInvoke(name,args) }; });
    await page.goto('http://127.0.0.1:1420');
    await expect(page.getByText('原生引擎已连接', { exact: true })).toBeVisible();
    await page.getByRole('button', { name: '清透演唱' }).click();
    await expect.poll(async () => (await command('status')).parameters.reverb).toBeCloseTo(0.18, 3);
    await page.getByRole('slider', { name: '人声增益', exact: true }).fill('4');
    await expect.poll(async () => (await command('status')).parameters.gain_db).toBe(4);
    await page.getByRole('switch', { name: /环境降噪/ }).check();
    await page.getByRole('combobox', { name: '降噪抑制量' }).selectOption('-10');
    await expect.poll(async () => (await command('status')).parameters.noise_suppress_db).toBe(-10);
    await page.getByRole('button', { name: '变声与扩展', exact: true }).click();
    await page.getByRole('switch', { name: /移调处理/ }).check();
    await page.getByRole('slider', { name: '移调半音', exact: true }).fill('7');
    await page.getByRole('slider', { name: '共振峰半音', exact: true }).fill('-2.5');
    await expect.poll(async () => (await command('status')).parameters.formant_semitones).toBe(-2.5);
    expect((await command('status')).parameters.pitch_semitones).toBe(7);
    await page.screenshot({ path: path.join(review, 'effects-desktop.png'), fullPage: true });
    await page.setViewportSize({width:390,height:844});
    await page.screenshot({ path: path.join(review, 'effects-mobile.png'), fullPage: true });
    expect(await page.evaluate(() => document.documentElement.scrollWidth <= innerWidth)).toBe(true);
    await page.setViewportSize({width:1440,height:1000});
    await page.getByRole('button', { name: '工作台', exact: true }).click();
    await page.getByRole('button', { name: '保存设置', exact: true }).click();
    await page.reload();
    await expect(page.getByRole('slider', { name: '人声增益', exact: true })).toHaveValue('4');
    const status = await command('status');expect(status.parameters.muted).toBe(true);expect(status.parameters.monitor).toBe(false);expect(status.parameters.broadcast_enabled).toBe(false);
    expect(status.parameters.pitch_enabled).toBe(true);expect(status.parameters.noise_suppression).toBe(true);
    expect(status.parameters.pitch_semitones).toBe(7);
    await page.screenshot({ path: path.join(review, 'desktop-connected.png'), fullPage: true });
  } finally { await command('shutdown');engine.stdin.end();reader.close();engine.kill(); }
});

test('malformed saved parameters recover to bounded settings', async ({ page }) => {
  await page.addInitScript(() => localStorage.setItem('resonvella.language.v1','zh-CN'));
  await page.addInitScript(() => localStorage.setItem('resonvella.session.v1', JSON.stringify({parameters:{gain_db:'broken',reverb:999,muted:false,monitor:true,pitch_semitones:99,formant_semitones:-99,noise_suppress_db:'bad'},capture:{bad:1}})));
  await page.goto('http://127.0.0.1:1420');
  await expect(page.getByRole('slider', { name: '人声增益', exact: true })).toHaveValue('0');
  await expect(page.getByRole('slider', { name: /空间/ })).toHaveValue('0.35');
  await expect(page.getByRole('button', { name: '人声静音', exact: true })).toBeVisible();
  await expect(page.getByRole('button', { name: /开启耳机监听/ })).toBeVisible();
});


test('English is the default; Chinese switch persists on desktop and mobile', async ({ page }) => {
  await page.goto('http://127.0.0.1:1420');
  await expect(page.getByRole('heading', {name:'Stream & sing'})).toBeVisible();
  await expect(page.locator('html')).toHaveAttribute('lang','en');
  await expect(page.getByRole('switch',{name:'Broadcast send'})).toBeDisabled();
  await expect(page.getByText('No supported virtual microphone is installed.',{exact:false})).toBeVisible();
  await page.screenshot({path:path.join(review,'desktop-en.png'),fullPage:true});
  await page.getByRole('button',{name:'Voice & effects',exact:true}).click();
  await expect(page.getByRole('slider',{name:'Pitch semitones',exact:true})).toBeVisible();
  await page.getByRole('button',{name:'Routing & devices',exact:true}).click();
  await expect(page.getByText('Resonvella driver: in development',{exact:true})).toBeVisible();
  await page.screenshot({path:path.join(review,'routing-en.png'),fullPage:true});
  await page.getByRole('button',{name:'Studio',exact:true}).click();
  await page.setViewportSize({width:390,height:844});
  await expect(page.getByRole('combobox',{name:'Language',exact:true})).toBeVisible();
  await page.screenshot({path:path.join(review,'mobile-en.png'),fullPage:true});
  expect(await page.evaluate(()=>document.documentElement.scrollWidth<=innerWidth)).toBe(true);
  await page.getByRole('combobox',{name:'Language',exact:true}).selectOption('zh-CN');
  await expect(page.getByRole('heading',{name:'直播与唱歌'})).toBeVisible();
  await expect(page.getByRole('button',{name:'温暖直播'})).toBeVisible();
  await page.reload();
  await expect(page.locator('html')).toHaveAttribute('lang','zh-CN');
  await expect(page.getByRole('heading',{name:'直播与唱歌'})).toBeVisible();
  await page.getByRole('combobox',{name:'Language',exact:true}).selectOption('en');
  await page.reload();
  await expect(page.getByRole('heading',{name:'Stream & sing'})).toBeVisible();
});
