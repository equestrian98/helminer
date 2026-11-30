import { ESPLoader, Transport } from 'esptool-js';
import { matchBoard } from './board.js';

export async function identify(port, log) {
  const transport = new Transport(port);
  const terminal = { clean() {}, write: log, writeLine: (s) => log(s + '\n') };
  // A fixed rate avoids reopening the native USB port between ROM and stub.
  const loader = new ESPLoader({
    transport,
    baudrate: 460800,
    romBaudrate: 460800,
    terminal,
  });
  try {
    await loader.main();
    if (
      !loader.IS_STUB ||
      loader.secureDownloadMode ||
      loader.chip.CHIP_NAME !== 'ESP32-S3'
    )
      throw Error('Dieses Gerät wird nicht unterstützt.');
    const security = await loader.getSecurityInfo();
    if (security.parsedFlags.SECURE_BOOT_EN || security.flashCryptCnt !== 0)
      throw Error(
        'Geschützte Geräte werden von diesem Flasher nicht beschrieben.',
      );
    const features = await loader.chip.getChipFeatures(loader);
    const id = matchBoard(
      loader.chip.CHIP_NAME,
      await loader.detectFlashSize(),
      features,
    );
    if (!id)
      throw Error(
        'Chip und Speicher passen zu keinem der drei HelMiner-Profile.',
      );
    return { id, loader, transport };
  } catch (error) {
    await transport.disconnect().catch(() => {});
    throw error;
  }
}

export async function install(session, board, mode, progress, status) {
  const { loader } = session;
  if (mode !== 'update' && mode !== 'factory')
    throw Error('Unbekannte Installationsart.');
  if (
    mode === 'update' &&
    (await loader.flashMd5sum(0x8000, 3072)) !== board.tableMd5
  )
    throw Error(
      'Das Partitionslayout passt nicht. Update vor dem Schreiben beendet.',
    );
  status('Firmware wird geladen und geprüft …');
  const response = await fetch(board.file);
  if (!response.ok) throw Error('Firmware konnte nicht geladen werden.');
  const image = new Uint8Array(await response.arrayBuffer());
  const digest = new Uint8Array(await crypto.subtle.digest('SHA-256', image));
  const hex = Array.from(digest, (b) => b.toString(16).padStart(2, '0')).join(
    '',
  );
  if (hex !== board.sha256 || image.length !== board.size)
    throw Error('Prüfsumme der Firmware stimmt nicht.');
  const factory = mode === 'factory';
  const address = factory ? 0 : 0x10000;
  const data = image.subarray(address);
  status(
    factory
      ? 'Speicher wird gelöscht und Firmware geschrieben …'
      : 'Anwendung wird aktualisiert …',
  );
  await loader.writeFlash({
    fileArray: [{ address, data }],
    flashMode: 'keep',
    flashSize: 'keep',
    flashFreq: 'keep',
    eraseAll: factory,
    compress: true,
    reportProgress: (_, written, total) =>
      progress(Math.floor((100 * written) / total)),
  });
  status('Geschriebenen Flash prüfen …');
  if (
    (await loader.flashMd5sum(address, data.length)) !==
    (factory ? board.factoryMd5 : board.appMd5)
  )
    throw Error('Prüfung des geschriebenen Flashs fehlgeschlagen.');
}
