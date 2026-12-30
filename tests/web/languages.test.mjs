import test from 'node:test';
import assert from 'node:assert/strict';
import { TEXT } from '../../web/editor/i18n.js';
import { MORE, NAMES, READY } from '../../web/editor/languages.js';
import { CATALOG } from '../../web/editor/catalog.js';
import { DESIGNS } from '../../web/editor/designs.js';

const holes = (v) => (String(v).match(/\{\w+\}/g) ?? []).sort().join();
test('the languages of the USB Suite: complete rows with the same placeholders', () => {
  assert.equal(Object.keys(MORE).length, 7);
  for (const l of Object.keys(MORE)) {
    for (const [key, text] of Object.entries(MORE[l])) {
      assert.ok(text?.length, `${l} ${key}`);
      if (TEXT.en[key]) assert.equal(holes(text), holes(TEXT.en[key]), `${l} ${key}`);
    }
    assert.equal(MORE[l].errors.length, TEXT.en.errors.length);
    for (const key of Object.keys(CATALOG)) assert.ok(NAMES[l][key], `${l} ${key}`);
    for (const d of DESIGNS) assert.equal(READY[l][d.id].length, 2, `${l} ${d.id}`);
  }
});
