// The editor inside the BMW CIC USB Suite: editor.html?app&lang=de. The app draws the bar with the buttons below it and
// writes the stick; this page says what is on it, and gives the file when the app asks.
//
//   to the app     {type:'ready'}, {type:'state', text, names, pages} after every change (text is '' while it cannot be saved),
//                  {type:'file', for, text} as the answer to 'give'
//   from the app   {type:'give', for}, {type:'language', lang}
import { $ } from '../analyzer/dom.js';

const asked = new URLSearchParams(location.search);
export const APP = asked.has('app');
export const appLanguage = asked.get('lang') ?? 'en';
if (APP) document.documentElement.classList.add('app');

export const send = (message) => { window.chrome?.webview?.postMessage(message); };
export function listen(answers) {
  window.chrome?.webview?.addEventListener('message', (e) => { answers[e.data?.type]?.(e.data); });
}
/** The same parts as on the web, in two columns: values on the left; pages, screen and the chosen element on the right. */
export function arrange() {
  $('library').prepend($('car'));
  const tools = $('view-tools'), row = document.createElement('div'), last = $('stage').parentElement;
  row.id = 'app-tools';
  row.append($('sizes'), $('play'), ...document.querySelector('.tools').children);
  tools.replaceChildren($('strip'), $('modes'), row);
  $('stage').append($('inspector'));
  last.dataset.app = '';
}
