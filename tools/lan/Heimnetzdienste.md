# HTTPS und Audit-Archiv für HelMiner

Der Heltec ist sofort unter seiner bisherigen Heimnetz-IP erreichbar. Die beiden Dienste in diesem Ordner sind optional und laufen auf einem Linux-Rechner im selben LAN, zum Beispiel einer kleinen VM auf Proxmox. Beide können unabhängig voneinander verwendet werden.

Für eine interne Adresse wie helminer.home.arpa und die Diagnose bei „Verbindung verweigert“ siehe [HTTPS im Heimnetz](HTTPS-im-Heimnetz.md). Dort steht auch die Einrichtung der optionalen Strommessung.

## HTTP mit eigenem DNS

1. Die IP im OLED ablesen und das Dashboard einmal per HTTP über diese IP öffnen.
2. Unter **Einstellungen → Hostname für HTTP im Heimnetz** den bestehenden Namen, etwa `helminer.home.arpa`, eintragen und mit der sechsstelligen OLED-PIN speichern.
3. Der lokale A-Record zeigt direkt auf den Miner. Der Browser kann darüber alle Änderungen speichern. Die IP bleibt als zweiter Zugang nutzbar. Die Einstellungen ändern keine DNS-Zone.

## Öffentlich vertrauenswürdiges HTTPS im privaten LAN

Für den Zertifikatsnamen eine Subdomain einer eigenen registrierten Domain verwenden. Ein möglicher Name wäre `helminer.example.org`, sofern du die öffentliche DNS-Zone verwaltest. Der lokal auflösbare Name für HTTP kann daneben weiter bestehen. Let’s Encrypt prüft den öffentlichen TXT-Eintrag für DNS-01. Clients im LAN lösen den HTTPS-Namen dagegen auf die private IP der Proxy-VM auf. Dazu genügt ein Eintrag im lokalen DNS. Eine Portweiterleitung aus dem Internet ist für DNS-01 entbehrlich.

1. Im HelMiner über die Geräte-IP **Hostname für HTTPS über den Reverse Proxy** eintragen und speichern. Den A-Record im LAN auf die **Proxy-VM** setzen. Falls ein AAAA-Record existiert, muss er ebenfalls einen erreichbaren Proxy bezeichnen.
2. Für INWX enthält der Ordner eine startfertige Docker-Compose-Konfiguration. Docker mit Compose auf der VM vorausgesetzt. Die Ports 80/443 der konfigurierten LAN-IP müssen frei sein. Die Beispiel-Datei anpassen.

   ```sh
   cp proxy.env.beispiel proxy.env
   chmod 600 proxy.env
   nano proxy.env
   docker compose --env-file proxy.env build
   docker compose --env-file proxy.env run --rm --no-deps https caddy validate --config /etc/caddy/Caddyfile
   docker compose --env-file proxy.env up -d
   docker compose --env-file proxy.env logs --tail 80 https
   ```

3. Die INWX-Zugangsdaten auf der VM hinterlegen. Bei einem INWX-Zugang mit mobileTAN im Block `dns inwx` zusätzlich `shared_secret {env.INWX_SHARED_SECRET}` eintragen und die passende Variable in proxy.env setzen. Für einen anderen DNS-Anbieter das zugehörige Caddy-Modul im Containerfile und im Caddyfile einsetzen. Ein schon vorhandener Reverse Proxy mit gültigem Zertifikat ist ebenfalls nutzbar.
4. Nach erfolgreicher Ausstellung die HTTPS-Adresse im LAN öffnen. Caddy erneuert das Zertifikat und hält seinen Schlüssel im persistenten Volume. Der Browser spricht HTTPS bis zum Proxy, der Proxy HTTP zum Heltec. Die Basis-Konfiguration akzeptiert Schreibzugriffe über die Standardports 80 bzw. 443 und den für das jeweilige Protokoll gespeicherten Namen. Ein eigener Proxy muss den ursprünglichen Host und Origin weitergeben.
5. Zur Prüfung Helligkeit ändern und mit der OLED-PIN speichern. Eine Warnung beim direkten Aufruf von http:// bleibt das normale Browserverhalten. Für rein interne Namen wie .home.arpa ist eine eigene vertrauenswürdige CA eine Alternative.

## Audit lokal und extern

Im Dashboard zeigt **Audit** die letzten 32 Ereignisse pro Start. Dazu zählen Startgrund bei einem Fehler, Pool-Verbindungswechsel, Kursabruf-Fehler, abgelehnte PIN und gespeicherte Änderungen. **JSON herunterladen** sichert den aktuellen Puffer. Vor der Zeitsynchronisation gibt es nur die Laufzeit. Ein Archivexport ist erst ab Aktivierung des jeweiligen Ziels vorgesehen. Es werden Ereignisse mit fest hinterlegten Meldungstexten und Gerätekennung exportiert. Wallet, PIN, Logindaten und HTTP-Anfrageinhalte sind keine Auditfelder.

1. Auf der VM Python 3, rclone und systemd installieren. Als der Benutzer, unter dem der Dienst laufen soll, `rclone config` ausführen. Das gewünschte Remote anlegen. Für SFTP die Hostschlüsselprüfung über `known_hosts_file` konfigurieren. Für FTP nach Möglichkeit FTPS aktivieren. Für Google Drive dem OAuth-Dialog folgen. Die Zugangsdaten bleiben auf der VM.
2. `rclone lsd helminer-sftp:` mit dem tatsächlichen Remote-Namen testen. Das gewählte Zielverzeichnis vor dem ersten Export auf dem Ziel anlegen und für diesen Zugang beschreibbar machen. Dann aus diesem Ordner installieren.

   ```sh
   install -d ~/.local/share/helminer ~/.config/helminer ~/.config/systemd/user
   install -m 700 archiv.py ~/.local/share/helminer/
   install -m 600 archiv.env.beispiel ~/.config/helminer/archiv.env
   nano ~/.config/helminer/archiv.env
   install -m 644 helminer-archiv.service helminer-archiv.timer ~/.config/systemd/user/
   systemctl --user daemon-reload
   systemctl --user enable --now helminer-archiv.timer
   ```

3. `MINER_URL` ist die vom Server erreichbare HTTP- oder HTTPS-Adresse. Die drei Zielvariablen ordnen die Auswahl im Dashboard einem rclone-Remote und einem Verzeichnis zu. Nur das genutzte Remote muss eingerichtet sein. Für Weiterbetrieb nach Abmeldung kann ein Administrator `loginctl enable-linger BENUTZER` ausführen.
4. Unter **Einstellungen → Audit-Export** ein Ziel auswählen und mit PIN speichern. Schon diese Änderung erzeugt ein erstes Ereignis für das gewählte Archiv. Der Dienst fragt etwa alle 15 Sekunden ab und schreibt JSONL-Dateien mit Gerätekennung, Startkennung und Ereignisnummern im Namen direkt ins gewählte Zielverzeichnis. Mit `journalctl --user -u helminer-archiv.service -n 40` und `rclone lsf -R helminer-sftp:helminer-audit` prüfen, ob die Datei angekommen ist.
5. Fehlgeschlagene Uploads bleiben in einer SQLite-Warteschlange auf der VM. Wiederholungen verwenden denselben Zielpfad. Beim Wechsel auf „Nur am Gerät“ endet die Markierung neuer Ereignisse für den Export. Bereits abgeholte Aufträge werden zugestellt. Bei abgeschalteter VM können Ereignisse durch einen Neustart oder das Überschreiben des 32er-Puffers verloren gehen. Erkannte Lücken meldet der Archivdienst im Journal.

### Quellen

- https://letsencrypt.org/docs/challenge-types/
- https://caddyserver.com/docs/automatic-https
- https://github.com/caddy-dns/inwx
- https://rclone.org/sftp/
- https://rclone.org/ftp/
- https://rclone.org/drive/
