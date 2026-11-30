const el = (id) => document.getElementById(id);
const euro = new Intl.NumberFormat('de-DE', {
  style: 'currency',
  currency: 'EUR',
  maximumFractionDigits: 2,
});
const percent = new Intl.NumberFormat('de-DE', {
  style: 'percent',
  signDisplay: 'exceptZero',
  maximumFractionDigits: 2,
});
let lastQuote,
  preview = 'logo',
  clock;
function renderScreen() {
  const price = preview === 'btc',
    time = preview === 'clock';
  document.querySelector('.oled img').hidden = price || time;
  el('screen-value').textContent = price
    ? lastQuote
      ? euro.format(lastQuote.price)
      : '–'
    : time
      ? new Date().toLocaleTimeString('de-DE')
      : 'HelMiner';
  el('screen-label').textContent = price
    ? '1 BTC IN EUR'
    : time
      ? 'LOKALE UHRZEIT'
      : 'FIRMWARE 10';
}
for (const button of document.querySelectorAll('[data-screen]')) {
  button.onclick = () => {
    clearInterval(clock);
    preview = button.dataset.screen;
    for (const other of document.querySelectorAll('[data-screen]'))
      other.setAttribute('aria-pressed', String(other === button));
    renderScreen();
    if (preview === 'clock') clock = setInterval(renderScreen, 1000);
  };
}
function positive(raw) {
  const value = Number(raw);
  if (!Number.isFinite(value) || value <= 0) throw Error('Ungültiger Kurs');
  return value;
}
async function refresh() {
  if (document.hidden) return;
  try {
    const response = await fetch(
      'https://www.bitstamp.net/api/v2/ticker/btceur/',
      {
        credentials: 'omit',
        cache: 'no-store',
        signal: AbortSignal.timeout(8000),
      },
    );
    if (!response.ok) throw Error('Ticker nicht erreichbar');
    const data = await response.json();
    const price = positive(data.last),
      open = positive(data.open_24),
      high = positive(data.high),
      low = positive(data.low);
    const date = new Date(positive(data.timestamp) * 1000);
    if (!Number.isFinite(date.getTime()) || date.getTime() > Date.now() + 60000)
      throw Error('Ungültige Kurszeit');
    if (lastQuote && date < lastQuote.date) throw Error('Ältere Kurszeit');
    lastQuote = { price, date };
    el('btc-last').textContent = euro.format(price);
    el('btc-change').textContent = percent.format(price / open - 1);
    el('btc-range').textContent = euro.format(high) + ' / ' + euro.format(low);
    const stale = Date.now() - date.getTime() > 5 * 60000;
    el('btc-status').textContent =
      (stale ? 'Letzter Kurs · ' : 'Stand ') +
      date.toLocaleString('de-DE', {
        day: '2-digit',
        month: '2-digit',
        hour: '2-digit',
        minute: '2-digit',
      });
    if (preview === 'btc') renderScreen();
  } catch {
    el('btc-status').textContent = lastQuote
      ? 'Letzter Kurs · ' + lastQuote.date.toLocaleString('de-DE')
      : 'Kurs nicht verfügbar';
  }
}
refresh();
setInterval(refresh, 60000);
document.addEventListener('visibilitychange', refresh);
