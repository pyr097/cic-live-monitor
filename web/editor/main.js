import { $ } from '../analyzer/dom.js';
import { startLanguage, setLanguage, lang } from '../analyzer/i18n.js';
import { openPreview } from './preview.js';
import { openThumbs } from './thumbs.js';
import { S, t, say, hooks, settle, restore, keepView, undo, redo, canUndo, canRedo, picked, open, carName, stockName } from './state.js';
import { stage, startStage, keys, play, useCar, useWidth } from './stage.js';
import { library } from './library.js';
import { inspector, alerts } from './inspector.js';
import { start, gallery, chooseCar, openFile, toCar, finished, result } from './dialogs.js';
import { APP, appLanguage, arrange, listen, send } from './host.js';
import { carSignals } from './cars.js';
import { icon } from './icons.js';

const label = (e, text) => { e.title = text; e.setAttribute('aria-label', text); };
function render(how) {
  settle();
  $('undo').disabled = !canUndo(); $('redo').disabled = !canRedo();
  if (how === 'typing') { if (S.mode === 'alerts') return; const typing = document.activeElement; stage(gallery); library(); typing.focus?.({ preventScroll: true }); return; }
  const focus = document.activeElement?.dataset?.f; // the parts are built again: the focus goes back to the same place
  for (const e of document.querySelectorAll('[data-i18n]')) e.textContent = t(e.dataset.i18n);
  for (const e of document.querySelectorAll('[data-i18n-label]')) label(e, t(e.dataset.i18nLabel));
  document.documentElement.lang = lang; document.title = `${t('title')} - BMW CIC Live Monitor`; document.body.dataset.mode = S.mode;
  $('search').placeholder = t('search'); $('about').textContent = t('about_' + S.mode);
  $('car-name').textContent = S.car ? carName() : t('chooseCar');
  for (const b of $('modes').children) b.setAttribute('aria-pressed', String(b.dataset.mode === S.mode));
  if (APP) { $('sizes').children[0].textContent = '8.8″'; $('sizes').children[1].textContent = '6.5″'; }
  for (const b of $('sizes').children) b.setAttribute('aria-pressed', String(Number(b.dataset.width) === S.width));
  $('play').replaceChildren(icon(S.playing ? 'pause' : 'play')); label($('play'), t(S.playing ? 'pause' : 'play'));
  stage(gallery); library(); inspector(); alerts();
  if (focus && document.activeElement === document.body) document.querySelector(`[data-f="${CSS.escape(focus)}"]`)?.focus({ preventScroll: true });
}

async function begin() {
  startLanguage(); hooks.render = render;
  if (APP) { setLanguage(appLanguage); arrange(); }
  document.documentElement.lang = lang;
  for (const e of document.querySelectorAll('[data-icon]')) e.prepend(icon(e.dataset.icon));
  try {
    [S.live, S.engines] = await Promise.all([openPreview(), fetch('editor/engines.json').then((r) => r.json()), openThumbs()]);
  } catch (e) { $('fatal').hidden = false; $('fatal').textContent = t('noPreview'); throw e; }
  if (matchMedia('(prefers-reduced-motion: reduce)').matches) S.playing = false;
  const known = restore();
  S.signals = S.car ? carSignals(S.car, S.engines) : null;
  S.live.language(lang); useWidth(); useCar();

  $('language').onclick = () => { setLanguage(lang === 'es' ? 'en' : 'es'); S.live.language(lang); say(''); render(); };
  $('undo').onclick = undo; $('redo').onclick = redo;
  $('car').onclick = chooseCar; $('to-car').onclick = toCar; $('restart').onclick = start;
  $('search').oninput = library;
  $('file').onchange = async () => { const f = $('file').files[0]; $('file').value = ''; if (f) await openFile(f); };
  for (const b of $('modes').children) b.onclick = () => open(S.at[b.dataset.mode], b.dataset.mode);
  for (const b of $('sizes').children) b.onclick = () => { S.width = Number(b.dataset.width); useWidth(); keepView(); render(); };
  $('play').onclick = () => { S.playing = !S.playing; keepView(); play(); render(); };
  $('dialog').onclick = (e) => { if (e.target === $('dialog')) $('dialog').close(); }; // outside of it
  startStage();
  document.addEventListener('keydown', (e) => {
    if ($('dialog').open) return;
    if (e.key === 'Escape' && (S.picked >= 0 || S.target)) { S.picked = -1; S.target = null; render(); return; }
    if (picked() && !e.defaultPrevented && (e.target === document.body || (/^(Delete|Backspace)$/.test(e.key) && !e.target.matches('input, select')))) { keys(e, picked(), S.picked); if (e.defaultPrevented) return; }
    if (!(e.ctrlKey || e.metaKey) || e.target.matches('input[type=text], input[type=number], input[type=search]')) return;
    const k = e.key.toLowerCase();
    if (k === 'z' && !e.shiftKey) { e.preventDefault(); undo(); } else if (k === 'y' || k === 'z') { e.preventDefault(); redo(); }
  });
  document.addEventListener('dragover', (e) => { if (e.dataTransfer.types.includes('Files')) e.preventDefault(); });
  document.addEventListener('drop', (e) => { const f = e.dataTransfer.files[0]; if (f) { e.preventDefault(); openFile(f); } });
  render(); play();
  if (APP) join();
  if (!known) start();
}
/** Tells the app what there is, and answers it. */
function join() {
  let timer;
  const tell = () => {
    const { pages, alerts } = S.model, some = pages.length || Object.keys(alerts).length;
    const { text, wrong } = some ? result() : { text: '', wrong: [] };
    send({ type: 'state', text: wrong.length ? '' : text, names: pages.map((p) => p.stock ? stockName(p.stock) : p.title), some: !!some });
  };
  hooks.kept = () => { clearTimeout(timer); timer = setTimeout(tell, 200); };
  listen({
    give: (m) => { send({ type: 'file', for: m.for, text: finished() }); },
    language: (m) => { setLanguage(m.lang); S.live.language(m.lang); say(''); if ($('dialog').open) $('dialog').close(); render(); tell(); if (!S.model.pages.length) start(); },
  });
  tell();
  send({ type: 'ready' });
}
begin();
