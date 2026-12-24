import { chromium } from '@playwright/test';
import fs from 'node:fs';
import path from 'node:path';
const root=path.resolve(import.meta.dirname,'../../..');
let browser;
for(let attempt=0;attempt<30;attempt++){
  try{browser=await chromium.connectOverCDP('http://127.0.0.1:9338');break;}
  catch{await new Promise(resolve=>setTimeout(resolve,300));}
}
if(!browser)throw new Error('Desktop WebView debugging endpoint did not become ready');
try{
  const pages=browser.contexts().flatMap(c=>c.pages());
  const page=pages.find(p=>/tauri(?:\.localhost|:\/\/)/.test(p.url()))||pages[0];
  if(!page)throw new Error('Native app page missing');
  await page.waitForURL(/tauri(?:\.localhost|:\/\/)/,{timeout:15000});
  await page.emulateMedia({reducedMotion:'reduce'});
  const capture=async name=>{await page.evaluate(()=>scrollTo(0,0));await page.waitForTimeout(100);const top=await page.locator('.sidebar').evaluate(el=>el.getBoundingClientRect().top);if(top!==0)throw new Error('Native sidebar displaced: '+top);await page.screenshot({path:path.join(root,'.impeccable/review',name),fullPage:false});};
  const language=page.getByRole('combobox',{name:'Language',exact:true});
  await language.selectOption('en');
  await page.getByText('Native engine connected',{exact:true}).waitFor({timeout:15000});
  await page.getByRole('button',{name:'Warm broadcast'}).click();
  await page.waitForTimeout(250);
  const status=()=>page.evaluate(()=>window.__TAURI_INTERNALS__.invoke('engine_request',{method:'status',params:{}}));
  const snapshot=await status();
  if(snapshot.version!=='0.3.0'||Math.abs(snapshot.parameters.warmth_db-2.5)>0.001||!snapshot.parameters.muted||snapshot.parameters.monitor||snapshot.parameters.broadcast_enabled)throw new Error('Native bridge, version or safe initial state failed');
  await page.getByRole('switch',{name:/Noise suppression/}).check();
  await page.getByRole('button',{name:'Voice & effects',exact:true}).click();
  await page.getByRole('switch',{name:/Pitch processing/}).check();
  await page.getByRole('slider',{name:'Pitch semitones',exact:true}).fill('3');
  await page.getByRole('slider',{name:'Formant semitones',exact:true}).fill('-1');
  await page.waitForTimeout(250);
  const effectSnapshot=await status();
  if(!effectSnapshot.parameters.noise_suppression||!effectSnapshot.parameters.pitch_enabled||effectSnapshot.parameters.pitch_semitones!==3||effectSnapshot.parameters.formant_semitones!==-1)throw new Error('Native effect controls failed');
  await capture('native-effects.png');
  await page.getByRole('button',{name:'Studio',exact:true}).click();
  await page.getByRole('switch',{name:'Broadcast send',exact:true}).isDisabled().then(disabled=>{if(!disabled)throw new Error('Missing virtual endpoint must disable broadcast send');});
  await capture('native-desktop.png');
  await language.selectOption('zh-CN');
  await page.getByRole('heading',{name:'直播与唱歌'}).waitFor();
  await capture('native-zh.png');
  const translated=await status();
  if(translated.parameters.pitch_semitones!==effectSnapshot.parameters.pitch_semitones)throw new Error('Language switch changed sound settings');
  await page.reload();
  await page.getByRole('heading',{name:'直播与唱歌'}).waitFor();
  await language.selectOption('en');
  fs.writeFileSync(path.join(root,'work/verification/desktop-report.json'),JSON.stringify({ok:true,scope:'Built Windows Tauri executable, real Rust/C++ IPC, effects, safe defaults, missing endpoint state, language switch and persistence. Audio not started in desktop check.',snapshot,effectSnapshot,languagePersistence:true,captureScope:'Actual WebView2 viewport at scroll zero, fullPage false; fixed sidebar rect top verified zero'},null,2));
  console.log('PASS: Windows 0.3, real IPC, effects, independent send state, English/Chinese persistence');
}finally{await browser.close();}
