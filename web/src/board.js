export function matchBoard(chip, size, features) {
  if (chip !== 'ESP32-S3') return null;
  const has = (text) => features.some((feature) => feature.startsWith(text));
  if (size === '16MB' && has('Embedded PSRAM 2MB')) return 'r2';
  if (size === '16MB' && has('Embedded PSRAM 8MB')) return 'r8';
  if (
    size === '8MB' &&
    has('Embedded Flash 8MB') &&
    !features.some((f) => /PSRAM/i.test(f))
  )
    return 'fn8';
  return null;
}
