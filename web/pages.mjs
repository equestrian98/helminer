import { readFile, writeFile } from 'node:fs/promises';

const pages = [
  [
    'miner',
    'Unsere Bitcoin-Miner',
    'Unterstützte Heltec-Platinen, Speicherprofile und Firmware für HelMiner.',
    'miner',
  ],
  [
    'shop',
    'HelMiner-Shop',
    'Geplante Fertigminer und Merch sowie die kostenlose HelMiner-Stickervorlage.',
    'shop',
  ],
  [
    'dokumentation',
    'Dokumentation',
    'HelMiner installieren, einrichten und mehrere Miner in einem Swarm betreiben.',
    'dokumentation',
  ],
  [
    'schnellstart',
    'Der erste Start',
    'HelMiner per USB flashen, mit WLAN verbinden und das lokale Dashboard öffnen.',
    'dokumentation',
  ],
  [
    'betrieb',
    'Pool, Shares und OLED',
    'Poolprofile, bestätigte Shares und OLED-Programme auf deinem HelMiner.',
    'dokumentation',
  ],
  [
    'swarm',
    'Swarm einrichten',
    'HelMiner im LAN entdecken und OLED-Programme in einer Gruppe verteilen.',
    'dokumentation',
  ],
];

function renderShop(template, catalog) {
  const planned = {
    fertigminer: [
      'Geplant',
      'Preis, Lieferumfang und Verkaufsstart stehen noch aus.',
    ],
    sticker: ['Entwurf', 'Auflage und Verkaufspreis sind offen.'],
  };
  for (const [id, [state, note]] of Object.entries(planned)) {
    const offer = catalog[id];
    let detail = '<p class="footnote">' + note + '</p>';
    if (offer !== null) {
      if (
        !offer ||
        !Number.isSafeInteger(offer.priceCents) ||
        offer.priceCents <= 0 ||
        typeof offer.checkoutUrl !== 'string'
      )
        throw Error('Unvollständiges Angebot: ' + id);
      const url = new URL(offer.checkoutUrl);
      if (url.protocol !== 'https:' || url.username || url.password)
        throw Error('Ungültiger Bestelllink: ' + id);
      const amount = new Intl.NumberFormat('de-DE', {
        style: 'currency',
        currency: 'EUR',
      }).format(offer.priceCents / 100);
      detail =
        '<p><strong>' +
        amount +
        '</strong></p><p><a class="button" href="' +
        url.href.replaceAll('&', '&amp;').replaceAll('"', '&quot;') +
        '">Zum Angebot</a></p>';
    }
    template = template
      .replace('<!--state:' + id + '-->', offer ? 'Im Verkauf' : state)
      .replace('<!--offer:' + id + '-->', detail);
  }
  return template;
}

export async function buildPages() {
  const home = await readFile('dist/index.html', 'utf8');
  const mainStart = home.indexOf('<main id="start">');
  const mainEnd = home.indexOf('</main>', mainStart);
  if (mainStart < 0 || mainEnd < 0)
    throw Error('Startseite enthält keinen Hauptbereich.');
  const header = home
    .slice(0, mainStart)
    .replace(/\s*<script type="module" src="\.\/js\/site\.js"><\/script>/, '')
    .replace('href="#flasher"', 'href="#inhalt"')
    .replace('href="#start"', 'href="./"');
  const footer = home
    .slice(mainEnd + '</main>'.length)
    .replace('href="#start"', 'href="./"');

  for (const [slug, title, description, section] of pages) {
    const current = slug === section ? 'page' : 'location';
    const pageHead = header
      .replace(
        /<title>[^<]+<\/title>/,
        '<title>' + title + ' · HelMiner</title>',
      )
      .replace(/(name="description"\s+content=")[^"]+/, '$1' + description)
      .replace('Zum Webflasher</a>', 'Zum Inhalt</a>')
      .replace(
        'href="./' + section + '.html"',
        'aria-current="' + current + '" href="./' + section + '.html"',
      );
    const crumb =
      '<nav class="crumb" aria-label="Brotkrumen"><a href="./">Start</a><span>/</span>' +
      (slug !== section
        ? '<a href="./dokumentation.html">Dokumentation</a><span>/</span>'
        : '') +
      '<span aria-current="page">' +
      title +
      '</span></nav>';
    let content = await readFile('pages/' + slug + '.html', 'utf8');
    if (slug === 'shop')
      content = renderShop(
        content,
        JSON.parse(await readFile('shop.json', 'utf8')),
      );
    await writeFile(
      'dist/' + slug + '.html',
      pageHead +
        '<main class="wrap subpage" id="inhalt">' +
        crumb +
        content +
        '</main>' +
        footer,
    );
  }
  const logo = await readFile('dist/logo.svg', 'utf8');
  const mark = logo.slice(logo.indexOf('<path'), logo.indexOf('</svg>'));
  const sticker =
    '<svg xmlns="http://www.w3.org/2000/svg" width="88mm" height="32mm" viewBox="0 0 264 96" role="img" aria-label="HelMiner">' +
    '<rect x="2" y="2" width="260" height="92" rx="22" fill="#fff" stroke="#2864c5" stroke-width="4"/>' +
    '<g transform="translate(16 15) scale(2)">' +
    mark +
    '</g>' +
    '<text x="88" y="59" font-family="Arial,sans-serif" font-weight="bold" font-size="35" fill="#163969">HelMiner</text></svg>';
  await writeFile('dist/helminer-sticker.svg', sticker);
}
