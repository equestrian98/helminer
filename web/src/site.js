import './snapshot.js';
const byId = (id) => document.getElementById(id);
const setStatus = (text) => {
  byId('status').textContent = text;
};
const repo = 'https://github.com/equestrian98/helminer';
const statsKey = 'helminer-project-stats-v1';
let clock;
for (const button of document.querySelectorAll('[data-screen]')) {
  button.onclick = () => {
    clearInterval(clock);
    for (const other of document.querySelectorAll('[data-screen]'))
      other.setAttribute('aria-pressed', String(other === button));
    const isClock = button.dataset.screen === 'clock';
    const draw = () => {
      byId('screen-value').textContent = isClock
        ? new Date().toLocaleTimeString('de-DE')
        : 'HelMiner';
    };
    document.querySelector('.oled img').hidden = isClock;
    byId('screen-label').textContent = isClock
      ? 'LOKALE UHRZEIT'
      : 'FIRMWARE 10';
    byId('screen-caption').textContent = isClock
      ? 'Uhrzeit im Browser'
      : 'Startlogo';
    draw();
    if (isClock) clock = setInterval(draw, 1000);
  };
}
function drawStats(data, info) {
  byId('stars').textContent = data.stargazers_count.toLocaleString('de-DE');
  byId('forks').textContent = data.forks_count.toLocaleString('de-DE');
  byId('pushed').textContent = new Date(data.pushed_at).toLocaleDateString(
    'de-DE',
  );
  byId('stats-note').textContent =
    info +
    ' · Stand ' +
    new Date(data.time).toLocaleString('de-DE') +
    '. Mining-Messwerte siehst du im Geräte-Dashboard.';
}
async function stats(force = false) {
  byId('refresh').disabled = true;
  let cached;
  try {
    try {
      cached = JSON.parse(localStorage.getItem(statsKey));
    } catch {}
    if (cached) drawStats(cached, 'GitHub · gespeicherter Stand');
    if (!force && cached && Date.now() - cached.time < 600000) return;
    const res = await fetch(
      'https://api.github.com/repos/equestrian98/helminer',
      { signal: AbortSignal.timeout(8500) },
    );
    if (!res.ok) throw Error();
    const data = await res.json();
    const snapshot = {
      time: Date.now(),
      pushed_at: data.pushed_at,
      stargazers_count: data.stargazers_count,
      forks_count: data.forks_count,
    };
    drawStats(snapshot, 'GitHub');
    try {
      localStorage.setItem(statsKey, JSON.stringify(snapshot));
    } catch {}
  } catch {
    if (cached) drawStats(cached, 'GitHub nicht erreichbar · letzter Abruf');
    else
      byId('stats-note').textContent =
        'GitHub-Daten sind zurzeit nicht verfügbar. Du kannst den Abruf wiederholen.';
  } finally {
    byId('refresh').disabled = false;
  }
}
byId('refresh').onclick = () => stats(true);
stats();

let manifest,
  session,
  usb,
  selectedPort,
  busy = false;
const mode = () => document.querySelector('input[name=mode]:checked').value;
function render() {
  const connected = Boolean(session);
  byId('connect').hidden = connected;
  byId('connect').disabled =
    busy || !manifest || !navigator.serial || !window.isSecureContext;
  byId('board').disabled = connected || busy;
  for (const radio of document.querySelectorAll('input[name=mode]'))
    radio.disabled = busy;
  byId('confirm-row').hidden = !connected;
  byId('confirm').disabled = busy;
  byId('write').hidden = byId('disconnect').hidden = !connected;
  byId('write').disabled = !byId('confirm').checked || busy || !connected;
  byId('disconnect').disabled = busy;
  if (connected) {
    const board = manifest.boards[session.id];
    byId('confirm-text').textContent =
      'Mein Platinenaufdruck passt zu Heltec ' +
      board.label +
      '. ' +
      (mode() === 'factory'
        ? 'Ich möchte alle Daten auf diesem Gerät löschen.'
        : 'Ich möchte meine bestehende HelMiner-Installation aktualisieren.');
  }
}
for (const input of document.querySelectorAll('input[name=mode]'))
  input.onchange = () => {
    byId('confirm').checked = false;
    render();
  };
byId('confirm').onchange = render;
function log(message) {
  const output = byId('log');
  output.textContent = (output.textContent + message).slice(-12000);
  output.scrollTop = output.scrollHeight;
}
async function closePort(reset) {
  const current = session;
  session = null;
  selectedPort = null;
  byId('confirm').checked = false;
  if (current) {
    if (reset) await current.loader.after('hard_reset').catch(() => {});
    await current.transport.disconnect().catch(() => {});
  }
  byId('state').textContent = 'Getrennt';
}
byId('connect').onclick = async () => {
  if (busy || session) return;
  busy = true;
  render();
  byId('log').textContent = '';
  byId('progress').hidden = true;
  try {
    selectedPort = await navigator.serial.requestPort();
    byId('logbox').hidden = false;
    setStatus('Chip und Speicher werden gelesen …');
    usb = await import('./usb.js');
    session = await usb.identify(selectedPort, log);
    if (byId('board').value !== 'auto' && byId('board').value !== session.id)
      throw Error(
        'Ausgewählte Variante und erkannter Chip stimmen nicht überein.',
      );
    const name = manifest.boards[session.id].label;
    byId('state').textContent = name;
    setStatus(
      'Heltec-Profil ' +
        name +
        ' erkannt. Prüfe den Platinenaufdruck vor dem Schreiben.' +
        (session.id === 'fn8'
          ? ' Der Starttest für V3.2 auf realer Hardware steht aus.'
          : ''),
    );
  } catch (e) {
    await closePort(true);
    setStatus(
      e.name === 'NotFoundError'
        ? 'Portauswahl abgebrochen.'
        : 'Verbindung fehlgeschlagen. ' + e.message,
    );
  } finally {
    busy = false;
    render();
  }
};
byId('disconnect').onclick = async () => {
  busy = true;
  render();
  await closePort(true);
  busy = false;
  render();
  setStatus('Verbindung getrennt.');
};
byId('write').onclick = async () => {
  if (busy || !session || !byId('confirm').checked) return;
  busy = true;
  render();
  const progress = byId('progress');
  progress.value = 0;
  progress.hidden = false;
  try {
    await usb.install(
      session,
      manifest.boards[session.id],
      mode(),
      (p) => {
        progress.value = p;
      },
      setStatus,
    );
    progress.value = 100;
    await closePort(true);
    setStatus(
      'Firmware geschrieben und auf dem Gerät verifiziert. Falls das OLED dunkel bleibt, PRG loslassen und RST kurz drücken.',
    );
  } catch (e) {
    await closePort(false);
    progress.hidden = true;
    setStatus(
      'Installation beendet. ' +
        e.message +
        ' Für einen neuen Versuch erneut verbinden.',
    );
  } finally {
    busy = false;
    render();
  }
};
navigator.serial?.addEventListener('disconnect', async (e) => {
  if (
    !busy &&
    selectedPort &&
    (e.target === selectedPort || e.port === selectedPort)
  ) {
    busy = true;
    render();
    await closePort(false);
    busy = false;
    render();
    setStatus('USB-Verbindung getrennt.');
  }
});
async function loadFirmware() {
  try {
    const res = await fetch('./firmware.json', { cache: 'no-cache' });
    if (!res.ok) throw Error();
    manifest = await res.json();
    byId('source').href = repo + '/tree/' + manifest.commit;
    for (const board of Object.values(manifest.boards)) {
      const link = document.createElement('a'),
        label = document.createElement('strong'),
        meta = document.createElement('small');
      link.href = board.file;
      link.download = board.file.split('/').pop();
      label.textContent = 'Heltec ' + board.label;
      meta.textContent =
        board.flash +
        ' MiB Flash · ' +
        (board.size / 1048576).toFixed(2).replace('.', ',') +
        ' MiB ↓';
      link.append(label, meta);
      byId('files').append(link);
    }
    if (!window.isSecureContext || !navigator.serial)
      setStatus(
        'Für USB diese Seite direkt per HTTPS in Chrome oder Edge am Desktop öffnen. Firmware-Downloads stehen unten bereit.',
      );
  } catch {
    manifest = null;
    setStatus('Firmware-Katalog nicht erreichbar. Bitte die Seite neu laden.');
    byId('files').textContent = 'Downloads momentan nicht verfügbar.';
  } finally {
    render();
  }
}
loadFirmware();
