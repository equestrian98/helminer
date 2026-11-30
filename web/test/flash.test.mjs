import { test } from 'node:test';
import assert from 'node:assert/strict';
import { readFile } from 'node:fs/promises';
import { createHash } from 'node:crypto';
import { matchBoard } from '../src/board.js';
import { install } from '../dist/js/usb.js';

const manifest = JSON.parse(
  await readFile(new URL('../dist/firmware.json', import.meta.url)),
);
const md5 = (bytes) => createHash('md5').update(bytes).digest('hex');
test('only exact S3 memory variants can match', () => {
  assert.equal(
    matchBoard('ESP32-S3', '16MB', ['Embedded PSRAM 2MB (AP)']),
    'r2',
  );
  assert.equal(
    matchBoard('ESP32-S3', '16MB', ['Embedded PSRAM 8MB (AP)']),
    'r8',
  );
  assert.equal(
    matchBoard('ESP32-S3', '8MB', ['Embedded Flash 8MB (GD)']),
    'fn8',
  );
  for (const args of [
    ['ESP32', '16MB', ['Embedded PSRAM 2MB']],
    ['ESP32-S3', '8MB', ['Embedded Flash 8MB', 'Unknown Embedded PSRAM']],
    ['ESP32-S3', '16MB', []],
  ])
    assert.equal(matchBoard(...args), null);
});
for (const [id, board] of Object.entries(manifest.boards)) {
  const image = await readFile(
    new URL('../dist/' + board.file, import.meta.url),
  );
  for (const mode of ['update', 'factory']) {
    test(id + ' ' + mode + ' writes the verified range', async (t) => {
      t.mock.method(globalThis, 'fetch', async () => new Response(image));
      const target = mode === 'factory' ? 0 : 0x10000;
      let writes = 0,
        checks = 0;
      const loader = {
        async flashMd5sum(addr, size) {
          checks++;
          return md5(image.subarray(addr, addr + size));
        },
        async writeFlash(opts) {
          writes++;
          assert.equal(opts.fileArray[0].address, target);
          assert.deepEqual(
            Buffer.from(opts.fileArray[0].data),
            image.subarray(target),
          );
          assert.equal(opts.eraseAll, mode === 'factory');
        },
      };
      await install(
        { loader },
        board,
        mode,
        () => {},
        () => {},
      );
      assert.equal(writes, 1);
      assert.equal(checks, mode === 'update' ? 2 : 1);
    });
  }
}
test('bad layout or corrupted image cannot start a write', async (t) => {
  const board = manifest.boards.r2;
  const loader = {
    flashMd5sum: async () => 'bad',
    writeFlash: () => assert.fail('unexpected write'),
  };
  await assert.rejects(
    install(
      { loader },
      board,
      'update',
      () => {},
      () => {},
    ),
    /Partitionslayout/,
  );
  t.mock.method(globalThis, 'fetch', async () => new Response('damaged'));
  await assert.rejects(
    install(
      { loader },
      board,
      'factory',
      () => {},
      () => {},
    ),
    /Prüfsumme/,
  );
});

test('wrong flash readback cannot report success', async (t) => {
  const board = manifest.boards.r2;
  const image = await readFile(
    new URL('../dist/' + board.file, import.meta.url),
  );
  t.mock.method(globalThis, 'fetch', async () => new Response(image));
  let written = false;
  const loader = {
    async writeFlash() {
      written = true;
    },
    async flashMd5sum() {
      return 'bad';
    },
  };
  await assert.rejects(
    install(
      { loader },
      board,
      'factory',
      () => {},
      () => {},
    ),
    /geschriebenen Flashs/,
  );
  assert.ok(written);
});
