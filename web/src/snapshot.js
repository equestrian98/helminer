const el = (id) => document.getElementById(id);
const number = (value, unit = '') =>
  Number.isFinite(value)
    ? value.toLocaleString('de-DE', { maximumFractionDigits: 2 }) + unit
    : '–';
let samples = [];
function plot() {
  const index = Number(el('measure').value),
    unit = { 0: ' kH/s', 1: ' °C', 8: ' W' }[index];
  const values = samples.map((row) => row[index]);
  const available = values.filter(Number.isFinite);
  const chart = el('trend'),
    summary = el('chart-summary');
  chart.hidden = !available.length;
  if (!available.length) {
    summary.textContent =
      index === 8
        ? 'Keine Leistungsmessung vorhanden. Wattwerte benötigen einen konfigurierten Stromsensor.'
        : 'Noch keine Messpunkte vorhanden.';
    return;
  }
  const min = Math.min(...available),
    max = Math.max(...available);
  const width = chart.width,
    height = chart.height,
    pad = 15;
  const context = chart.getContext('2d');
  context.clearRect(0, 0, width, height);
  const palette = getComputedStyle(chart);
  context.strokeStyle = palette.getPropertyValue('--line').trim();
  context.lineWidth = 1;
  for (const y of [pad, height / 2, height - pad]) {
    context.beginPath();
    context.moveTo(0, y);
    context.lineTo(width, y);
    context.stroke();
  }
  context.fillStyle = context.strokeStyle = palette
    .getPropertyValue('--accent')
    .trim();
  context.lineWidth = 2;
  let previous = null;
  values.forEach((value, i) => {
    if (!Number.isFinite(value)) {
      previous = null;
      return;
    }
    const x = pad + (i * (width - 2 * pad)) / Math.max(1, values.length - 1);
    const y =
      min === max
        ? height / 2
        : height - pad - ((value - min) * (height - 2 * pad)) / (max - min);
    if (previous) {
      context.beginPath();
      context.moveTo(...previous);
      context.lineTo(x, y);
      context.stroke();
    }
    context.fillRect(x - 1.5, y - 1.5, 3, 3);
    previous = [x, y];
  });
  summary.textContent =
    available.length +
    ' Messpunkte · 10 Sekunden pro Intervall · Minimum ' +
    number(min, unit) +
    ' · Maximum ' +
    number(max, unit) +
    '. Älteste Werte links.';
}
let read = 0;
el('snapshot-file').onchange = async (event) => {
  const sequence = ++read,
    file = event.target.files[0];
  el('snapshot-view').hidden = true;
  el('snapshot-status').textContent = '';
  if (!file) return;
  try {
    if (file.size > 512 * 1024) throw Error();
    const data = JSON.parse(await file.text());
    if (sequence !== read) return;
    if (
      !Array.isArray(data.history) ||
      data.history.length > 360 ||
      !Number.isFinite(data.ok) ||
      !data.history.every(
        (row) => Array.isArray(row) && Number.isFinite(row[0]),
      )
    )
      throw Error();
    samples = data.history;
    el('snap-rate').textContent = number(data.rate, ' kH/s');
    el('snap-ok').textContent = number(data.ok);
    el('snap-total').textContent = number(data.totalOk);
    el('snap-temp').textContent = number(data.temp, ' °C');
    el('snapshot-view').hidden = false;
    plot();
    el('snapshot-status').textContent = 'Lokale Momentaufnahme geladen.';
  } catch {
    if (sequence === read)
      el('snapshot-status').textContent =
        'Bitte eine gültige JSON-Datei aus /api/stats von HelMiner 10 auswählen.';
  }
};
el('measure').onchange = plot;

window.addEventListener('helminer-theme', () => {
  if (!el('snapshot-view').hidden) plot();
});
