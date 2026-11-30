import { buildPages } from './pages.mjs';
import { build } from 'esbuild';
import { createHash } from 'node:crypto';
import { execFileSync } from 'node:child_process';
import { readFile, writeFile, mkdir, cp, rm, copyFile } from 'node:fs/promises';
import path from 'node:path';
import { fileURLToPath } from 'node:url';

process.chdir(path.dirname(fileURLToPath(import.meta.url)));
const buildRoot = process.env.PIO_BUILD_DIR || '../.pio/build';
const commit =
  process.env.HELMINER_FIRMWARE_COMMIT ||
  execFileSync('git', ['rev-parse', 'HEAD'], { encoding: 'utf8' }).trim();
if (!/^[0-9a-f]{40}$/.test(commit)) throw Error('Invalid firmware revision');
const profiles = [
  ['r2', 'V4 · R2', 'Heltec-WiFi-LoRa-32-V4', 16],
  ['r8', 'V4 · R8', 'Heltec-WiFi-LoRa-32-V4-R8', 16],
  ['fn8', 'V3.2 · FN8', 'HelMiner-WiFi-LoRa-32-V3-2', 8],
];
const hash = (buffer, algorithm = 'sha256') =>
  createHash(algorithm).update(buffer).digest('hex');
await rm('dist', { recursive: true, force: true });
await cp('public', 'dist', { recursive: true });
await mkdir('dist/licenses', { recursive: true });
for (const [src, dest] of [
  ['../LICENSE', 'HelMiner'],
  ['node_modules/esptool-js/LICENSE', 'esptool-js'],
  ['node_modules/pako/LICENSE', 'pako'],
  ['node_modules/atob-lite/LICENSE.md', 'atob-lite'],
]) {
  await copyFile(src, 'dist/licenses/' + dest + '.txt');
}
await cp('../licenses', 'dist/licenses/firmware', { recursive: true });
await build({
  entryPoints: ['src/site.js', 'src/usb.js'],
  bundle: true,
  format: 'esm',
  outdir: 'dist/js',
  splitting: true,
  chunkNames: 'chunks/[name]-[hash]',
  minify: true,
  target: 'es2022',
});
const manifest = { version: '10', commit, boards: {} };
await mkdir('dist/firmware', { recursive: true });
for (const [id, label, env, flash] of profiles) {
  const directory = path.join(buildRoot, env);
  const factory = await readFile(path.join(directory, 'factory.bin'));
  const app = await readFile(path.join(directory, 'firmware.bin'));
  const table = await readFile(path.join(directory, 'partitions.bin'));
  if (
    factory[0] !== 0xe9 ||
    factory.readUInt16LE(12) !== 9 ||
    factory[3] >> 4 !== (flash === 16 ? 4 : 3) ||
    app[0] !== 0xe9 ||
    app.readUInt16LE(12) !== 9 ||
    !factory.subarray(0x10000).equals(app) ||
    table.length !== 3072 ||
    !factory.subarray(0x8000, 0x8c00).equals(table)
  )
    throw Error('Unexpected image: ' + env);
  const digest = hash(factory),
    file = 'firmware/' + id + '-' + digest.slice(0, 16) + '.bin';
  await writeFile('dist/' + file, factory);
  manifest.boards[id] = {
    label,
    flash,
    file,
    size: factory.length,
    sha256: digest,
    tableMd5: hash(table, 'md5'),
    appMd5: hash(app, 'md5'),
    factoryMd5: hash(factory, 'md5'),
  };
}
await writeFile('dist/firmware.json', JSON.stringify(manifest, null, 2) + '\n');
await writeFile(
  'dist/firmware/SHA256SUMS',
  Object.values(manifest.boards)
    .map((b) => b.sha256 + '  ' + path.basename(b.file))
    .join('\n') + '\n',
);
const bytes = (await readFile('../src/helMinerBootLogo.h', 'utf8'))
  .match(/0x[\da-f]{2}/gi)
  .map(Number);
const pixels = bytes
  .flatMap((byte, i) =>
    Array.from({ length: 8 }, (_, bit) =>
      byte & (1 << bit)
        ? 'M' + ((i % 4) * 8 + bit) + ' ' + (i >> 2) + 'h1v1h-1z'
        : '',
    ),
  )
  .join('');
await writeFile(
  'dist/logo.svg',
  '<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 32 32"><path fill="#4287ed" d="' +
    pixels +
    '"/></svg>',
);

await buildPages();
