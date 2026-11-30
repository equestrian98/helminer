# HelMiner

Bitcoin-Mining-Firmware für das integrierte OLED des Heltec WiFi LoRa 32. Diese Quellen entsprechen dem HelMiner-10-Teststand. Der ESP32-S3 berechnet SHA-256d und verbindet sich per Stratum V1 mit dem konfigurierten Pool. Das lokale Dashboard zeigt Hashrate, bestätigte Shares und Gerätewerte. Mehrere Geräte können ihre Hashraten in einem Swarm zusammenführen.

[Webflasher öffnen](https://helminer-usb.equestrian.chatgpt.site) · [Projektseite selbst hosten](web/README.md)

## Unterstützte Buildprofile

| Board | PlatformIO-Umgebung | Flash |
|---|---|---|
| Heltec WiFi LoRa 32 V4 mit ESP32-S3R2 | `Heltec-WiFi-LoRa-32-V4` | 16 MiB |
| Heltec WiFi LoRa 32 V4 mit ESP32-S3R8 | `Heltec-WiFi-LoRa-32-V4-R8` | 16 MiB |
| Heltec WiFi LoRa 32 V3.2 mit ESP32-S3FN8 | `HelMiner-WiFi-LoRa-32-V3-2` | 8 MiB |

Für alle drei Profile gibt es einen Firmwarebuild. Ein Test an echter V3.2-Hardware steht aus.

## Selbst bauen

Voraussetzungen sind Git, Python 3 und PlatformIO Core **6.1.18**. Der erste Build lädt die Toolchain und die in `platformio.ini` festgelegten Bibliotheken. Die Firmware basiert auf Espressif32 6.6.0 und Arduino-ESP32 2.0.14.

```sh
git clone https://github.com/equestrian98/helminer.git
cd helminer
python3 -m venv .venv
source .venv/bin/activate
python -m pip install platformio==6.1.18
pio run
```

Unter Windows PowerShell nach dem Klonen im Projektverzeichnis:

```powershell
py -3 -m venv .venv
.\.venv\Scripts\python.exe -m pip install platformio==6.1.18
.\.venv\Scripts\pio.exe run
```

`pio run` baut alle drei Profile. Für ein einzelnes Board beispielsweise `pio run -e Heltec-WiFi-LoRa-32-V4-R8` verwenden. Die Ausgaben liegen unter `.pio/build/<Umgebung>/`.

| Datei | Verwendung |
|---|---|
| `firmware.bin` | Anwendung für ein kompatibles vorhandenes HelMiner-Layout |
| `factory.bin` | Zusammengeführtes Erstinstallationsimage mit Bootloader, Partitionstabelle und Anwendung |
| `partitions.bin` | Partitionstabelle des gewählten Profils |

Ein Werksimage überschreibt vorhandene Geräteeinstellungen. Vor einem Update müssen Boardvariante, Flashgröße und bestehendes Partitionslayout zusammenpassen.

## Orientierung im Projekt

- **Firmware** liegt unter [src](src). Der Einstieg ist [NerdMinerV2.ino.cpp](src/NerdMinerV2.ino.cpp). OLED-Programme, Swarm, Weboberfläche und lokales HTTPS werden mitkompiliert.
- **Bedienung** erläutert die [HelMiner-10-Anleitung](docs/HelMiner-10.txt). Die dort genannten Windows-Starter beziehen sich auf das gepackte USB-Testpaket.
- **Windows-Werkzeuge** liegen als Skriptquellen unter [tools/windows](tools/windows). Die Prüfsummen im bisherigen Updater gehören zu den Images des HelMiner-10-Testpakets. Für neue Releases werden Firmware, Werkzeug und passende Prüfsummen gemeinsam paketiert.
- **Optionale LAN-Dienste** liegen unter [tools/lan](tools/lan). Für Geräte-HTTPS und Swarm genügt die Firmware.
- **Eigenständige USB-Installationspakete für Linux und Windows** werden im [Releaseplan](https://github.com/equestrian98/helminer/issues/1) verfolgt.

## Herkunft und Lizenzen

HelMiner basiert auf [BitMaker-hub/NerdMiner_v2, Commit 2175ca6](https://github.com/BitMaker-hub/NerdMiner_v2/tree/2175ca638af77311bf6db6d81c21b5a6284209d0). Dieser Import umfasst die für die Heltec-Profile benötigten Quellen und die HelMiner-Erweiterungen. Der ursprüngliche MIT-Lizenztext und die Copyright-Hinweise stehen in [LICENSE](LICENSE). Die Quelldateien enthalten weitere Herkunftshinweise.

Lizenztexte für verwendete Bibliotheken stehen unter [licenses](licenses). Esptool hat einen eigenen [Lizenztext](tools/windows/Werkzeuge/LICENSE-esptool.txt). Die eingebettete englische Textfassung des Bitcoin-Whitepapers enthält den Copyright- und Lizenzhinweis von Satoshi Nakamoto. Ihre Quelle ist [Mastering Bitcoin, Anhang A](https://github.com/bitcoinbook/bitcoinbook/blob/develop/appa_whitepaper.adoc).
