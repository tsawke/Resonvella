import { useEffect, useState } from 'react';
import messages from './messages.json';
export type Language = 'en' | 'zh-CN';
const key = 'resonvella.language.v1';
export function getLanguage(): Language { try { return localStorage.getItem(key)==='zh-CN'?'zh-CN':'en'; } catch { return 'en'; } }
let currentLanguage: Language = getLanguage();
export function t(text: string): string {
  if(currentLanguage!=='zh-CN')return text;
  const translated=(messages as Record<string,string>)[text.trim()];
  return translated===undefined?text:text.replace(text.trim(),translated);
}
export function useLanguage(): [Language, (language: Language) => void] {
  const [language, update] = useState<Language>(currentLanguage);
  function setLanguage(next: Language) { currentLanguage=next;update(next);try {localStorage.setItem(key,next);}catch{/* Keep language usable if storage is read-only. */} }
  useEffect(()=>{document.documentElement.lang=language;document.title=language==='en'?'Resonvella — Audio Studio':'Resonvella — 声音工作室';},[language]);
  return [language,setLanguage];
}
