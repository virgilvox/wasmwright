// host-bundle.mjs: build web/host-bundle.js, wasmcart's web host for the one-file
// player pages, from the wasmcart npm package at a pinned version.
// usage: node tools/host-bundle.mjs <wasmcart version> [out.js]
// It installs wasmcart and esbuild into a temporary folder, bundles CartHostWeb
// with fflate's deflateSync and inflateSync as window.RW (the names the games'
// pages read), writes the version on the first line and removes the folder.
import { execFileSync } from 'node:child_process';
import fs from 'node:fs';
import { builtinModules } from 'node:module';
import os from 'node:os';
import path from 'node:path';
import { fileURLToPath } from 'node:url';

const ESBUILD = '0.28.2';
const [version, outArg] = process.argv.slice(2);
if (!version || !/^\d+\.\d+\.\d+$/.test(version)) {
  console.error('usage: host-bundle.mjs <wasmcart version, like 0.47.3> [out.js]');
  process.exit(2);
}
const root = path.resolve(path.dirname(fileURLToPath(import.meta.url)), '..');
const out = path.resolve(outArg ?? path.join(root, 'web/host-bundle.js'));

const tmp = fs.mkdtempSync(path.join(os.tmpdir(), 'ww-host-'));
try {
  fs.writeFileSync(path.join(tmp, 'package.json'), '{"private":true,"type":"module"}');
  // --ignore-scripts: the window and GPU binaries are for the Node player, not the page.
  execFileSync(
    'npm',
    ['install', '--no-audit', '--no-fund', '--ignore-scripts', `wasmcart@${version}`, `esbuild@${ESBUILD}`],
    { cwd: tmp, stdio: 'inherit' },
  );
  const entry = path.join(tmp, 'entry.js');
  fs.writeFileSync(
    entry,
    [
      "import { CartHostWeb } from 'wasmcart/web';",
      "import { deflateSync, inflateSync } from 'fflate';",
      'window.RW = { CartHostWeb, deflateSync, inflateSync };',
      '',
    ].join('\n'),
  );
  const { build } = await import(path.join(tmp, 'node_modules/esbuild/lib/main.js'));
  const result = await build({
    entryPoints: [entry],
    bundle: true,
    format: 'iife',
    platform: 'browser',
    minify: true,
    write: false,
    absWorkingDir: tmp,
    // Node built-ins sit behind the glue's Node branch; a page never reaches them.
    external: [...builtinModules, ...builtinModules.map((m) => `node:${m}`)],
    logLevel: 'warning',
  });
  const code = result.outputFiles[0].text;
  const head = `/* wasmcart ${version} web host (MIT, github.com/wasmcart/wasmcart), built by tools/host-bundle.mjs */\n`;
  fs.writeFileSync(out, head + code);
  console.log(`wrote ${out} (${(code.length / 1024).toFixed(0)} KB, wasmcart ${version})`);
} finally {
  fs.rmSync(tmp, { recursive: true, force: true });
}
