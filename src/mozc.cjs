'use strict';
// One outstanding request. Only hiragana goes into the local Mozc instance.
const fs = require('node:fs');
const readline = require('node:readline');
async function main() {
  const m = await require('./hechima-wasm.js')({print() {}, printErr() {}});
  m.FS.writeFile('/mozc.data', fs.readFileSync(__dirname + '/mozc.data'));
  if (m.ccall('hechima_init', 'number', ['string'], ['/mozc.data'])) throw Error();
  const lines = readline.createInterface({input: process.stdin});
  for await (const kana of lines) {
    const result = new Set();
    if (/^[ぁ-んー]{1,144}$/u.test(kana)) {
      const json = m.ccall('hechima_convert', 'string', ['string', 'number'], [kana, 10]);
      const parts = JSON.parse(json || '{}').segments || [];
      // First choice, then alternatives changing one segment at a time.
      if (parts.length && parts.map(p => p.key).join('') === kana) {
        const words = parts.map(p => p.candidates[0] || p.key);
        result.add(words.join(''));
        for (let rank = 1; rank < 10 && result.size < 32; ++rank) {
          for (let i = 0; i < parts.length && result.size < 32; ++i) {
            const value = parts[i].candidates[rank];
            if (value) result.add(words.map((w,j) => j === i ? value : w).join(''));
          }
        }
      }
    }
    process.stdout.write([...result].filter(s => s && s.length <= 144 && !/[\0\r\n\t]/.test(s)).join('\t') + '\n');
  }
}
main().catch(() => process.exit(1));
