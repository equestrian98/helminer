# HelMiner-Webflasher

Statische Projektseite mit USB-Flasher für die drei HelMiner-10-Profile. Die Anwendung lädt Espressifs esptool-js erst beim Verbinden. Firmware, Schriften (Systemfonts) und USB-Code benötigen zur Laufzeit kein CDN. Die Projektzahlen stammen aus der öffentlichen GitHub-API und werden zehn Minuten im Browser zwischengespeichert.

## Lokal bauen

Im Repository zuerst alle drei Firmwareprofile laut Haupt-README mit `pio run` bauen. Dann mit Node.js 22 oder neuer im Ordner `web` ausführen:

```sh
npm ci
npm run build
node --test test/flash.test.mjs
python -m http.server 8080 --directory dist
```

Im Browser `http://localhost:8080` öffnen. Für eine Veröffentlichung den Inhalt von `dist/` auf einem HTTPS-Webserver bereitstellen. Relative Pfade unterstützen auch Hosting unter einem Unterverzeichnis. `firmware.json` verweist auf die Images und den gebauten Git-Commit. Für gemountete Buildprodukte kann `PIO_BUILD_DIR` auf den PlatformIO-Buildordner zeigen, `HELMINER_FIRMWARE_COMMIT` auf die vollständige zugehörige Revision.

## USB-Verhalten

Die Portauswahl startet nur nach einem Klick. Der Browser prüft ESP32-S3, Flash und eingebetteten Speicher. Weil andere Hersteller dieselben Chips verwenden können, bestätigt der Nutzer zusätzlich seinen Platinenaufdruck. Das Update prüft die MD5-Summe der 3072 Byte langen Partitionstabelle bei 0x8000 und schreibt die Anwendung ab 0x10000. Die Erstinstallation löscht den Flash und schreibt das zusammengeführte Image ab 0x0. Downloads werden vor dem Schreiben mit SHA-256 geprüft, geschriebene Bytes danach per Geräte-MD5. Die USB-Protokolle bleiben lokal.

Die automatischen Tests prüfen die drei Varianten und beide Schreibpfade mit einem simulierten Gerät. Ein physischer USB-Test gehört zur Release-Abnahme.

## Mining-Statistik

Im Geräte-Dashboard die JSON-Antwort von `/api/stats` als Datei speichern. Unter **Projektzahlen → Eigene Mining-Statistik ansehen** lässt sich die Datei lokal öffnen. Der Verlauf verwendet die Zehnsekunden-Messpunkte der Firmware. Leistung wird nur bei vorhandenen Wattwerten dargestellt.

## Darstellung und Bildnachweis

Das Farbschema folgt zunächst dem Betriebssystem. Die Auswahl im Seitenkopf wird im Browser gespeichert. Der BTC/EUR-Kurs stammt wie auf dem Gerät vom öffentlichen Bitstamp-Ticker. Der Zeitstempel bezeichnet den Kursstand der Börse.

Das Produktbild zeigt das Heltec WiFi LoRa 32 V4. Bild © Heltec Automation, [Datenblatt V4.2.0, Titelseite](https://resource.heltec.cn/download/WiFi_LoRa_32_V4/datasheet/WiFi_LoRa_32_V4.2.0.pdf). Der Bildnachweis steht auch unter der Abbildung.

## Unterseiten und Shop

Die Hauptnavigation führt zur Minerübersicht, zum Shop und zur Dokumentation. Inhalte unter `web/pages/` werden beim Build als eigenständige HTML-Dateien ausgegeben. Header, Fußzeile und Farbwahl stammen von der Startseite. Der Shop führt geplante physische Artikel und einen direkt herunterladbaren Logo-Sticker. Die physischen Artikel haben derzeit keine veröffentlichten Preise oder Bestellmöglichkeit.

Für den Verkaufsstart kann in `shop.json` beim betreffenden Artikel `null` durch ein Objekt mit `priceCents` (positiver ganzzahliger Eurocentbetrag) und `checkoutUrl` (HTTPS-Adresse des tatsächlich eingerichteten Angebots) ersetzt werden. Vor Veröffentlichung Beschreibung, Lieferumfang und Preis mit dem verlinkten Angebot abgleichen. Nach dem Build führt „Zum Angebot“ zum Bestellweg des Händlers. Rücksetzen auf `null` deaktiviert den Bestelllink.
