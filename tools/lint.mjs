#!/usr/bin/env node
// lint.mjs: the house writing rules over a game's words, its docs, comments
// and strings alike. Exits 1 and lists file:line for each break.
//
//   node tools/lint.mjs [path ...]      # default: the current folder
//
// The rules: no em dashes and no en dashes used as one, no double hyphen with
// spaces around it standing in for a dash, and no emoji. Code that spells `--` (i--, --flag, CSS
// variables) passes; only a double hyphen with spaces around it is prose.
import { readdirSync, readFileSync, statSync } from 'node:fs';
import { extname, join } from 'node:path';

const TEXT = new Set(['.md', '.txt', '.html', '.css', '.c', '.h', '.cpp', '.hpp', '.js', '.mjs', '.ts', '.rb', '.json', '.sh', '.py']);
const SKIP = new Set(['node_modules', '.git', 'third_party', 'vendor', 'build', 'dist', '_ref']);
const RULES = [
  [/\u2014/, 'em dash'],
  [/ \u2013 /, 'en dash used as a dash'],
  [/(^|[^-!<])\s--\s(?!-)/, 'double hyphen used as a dash'],
  [/\p{Extended_Pictographic}/u, 'emoji'],
];

function* files(path) {
  const st = statSync(path);
  if (st.isFile()) {
    if (TEXT.has(extname(path))) yield path;
    return;
  }
  for (const name of readdirSync(path)) {
    if (SKIP.has(name) || name.startsWith('build')) continue;
    yield* files(join(path, name));
  }
}

const roots = process.argv.slice(2);
const found = [];
for (const root of roots.length > 0 ? roots : ['.']) {
  for (const file of files(root)) {
    readFileSync(file, 'utf8')
      .split('\n')
      .forEach((line, i) => {
        for (const [re, what] of RULES) if (re.test(line)) found.push(`${file}:${i + 1}: ${what}`);
      });
  }
}
for (const f of found) console.log(f);
if (found.length > 0) {
  console.error(`${found.length} writing rule breaks`);
  process.exit(1);
}
console.log('writing rules: clean');
