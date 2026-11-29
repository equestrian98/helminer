Ab HelMiner 10 ist HTTPS auch direkt auf dem Miner möglich. Siehe HelMiner-10.txt. Diese Anleitung gilt für den optionalen Proxybetrieb mit HTTP am Miner.

# HTTPS für helminer.home.arpa

Der ESP32-S3 bedient HTTP auf Port 80. Der Eintrag „Hostname für HTTPS“ erlaubt Schreibzugriffe mit diesem Namen. Zum Öffnen von HTTPS braucht der Name zusätzlich einen erreichbaren Reverse Proxy auf TCP-Port 443. Für diesen internen DNS-Namen verwendet das LAN-Profil die eigene Zertifizierungsstelle von Caddy. Den Betrieb mit einer registrierten Domain und Let’s Encrypt beschreibt Heimnetzdienste.md.

## Prüfen, wo die Verbindung endet

Auf dem Windows-PC in PowerShell ausführen.

```powershell
Resolve-DnsName helminer.home.arpa -Type A
Resolve-DnsName helminer.home.arpa -Type AAAA
Test-NetConnection helminer.home.arpa -Port 443
```

Der A-Eintrag muss die LAN-IP des Proxys liefern. Das mitgelieferte Compose-Profil bindet IPv4. Einen vorhandenen AAAA-Eintrag nur verwenden, wenn der Proxy auch unter der angegebenen IPv6-Adresse auf 443 erreichbar ist. Bei fehlgeschlagenem TCP-Test auf der Proxy-VM Dienststatus, Portbindung und die Firewall-Regel für das LAN prüfen. Eine Zertifikatswarnung nach erfolgreicher Verbindung betrifft anschließend das Vertrauen auf dem Client. Ein HTTP-Fehler 502 von Caddy weist auf den nächsten Abschnitt zum Miner hin.

## Auf einer Linux-VM im LAN mit Docker Compose

1. Vom PC im Browser die HTTP-IP des Miners vom OLED öffnen. Unter **Einstellungen → DNS und HTTPS** den HTTPS-Hostnamen eintragen und mit Geräte-PIN speichern. Den lokalen DNS-Eintrag für diesen Namen auf die Proxy-VM setzen. Die HTTP-IP bleibt als direkter Zugang nutzbar.
2. Diesen Ordner auf die VM kopieren. Falls dort bereits ein Caddy auf Port 443 läuft, den Site-Block aus Caddyfile.lan samt meter.caddy in dessen Konfiguration übernehmen und die beiden Variablen durch die echten Werte ersetzen. Für eine neue Installation in diesem Ordner arbeiten und in lan.env die beiden Beispiel-IPs ersetzen.

```sh
cp lan.env.beispiel lan.env
nano lan.env
docker compose --env-file lan.env -f compose.lan.yaml config
docker compose --env-file lan.env -f compose.lan.yaml up -d
docker compose --env-file lan.env -f compose.lan.yaml ps
docker compose --env-file lan.env -f compose.lan.yaml logs --tail 50 https
docker compose --env-file lan.env -f compose.lan.yaml cp https:/data/caddy/pki/authorities/local/root.crt ./HelMiner-LAN-CA.crt
openssl x509 -in HelMiner-LAN-CA.crt -noout -fingerprint -sha256
```

3. Nur die öffentliche Datei HelMiner-LAN-CA.crt über einen vertrauenswürdigen Weg auf den PC kopieren. Den SHA-256-Fingerabdruck prüfen. Ein vertrautes Stammzertifikat gilt für alle Zertifikate dieser CA. Der zugehörige private Schlüssel bleibt im persistenten Datenvolume der Proxy-VM. Unter Windows im Konto des Nutzers importieren.

```powershell
certutil -user -addstore Root .\HelMiner-LAN-CA.crt
```

4. https://helminer.home.arpa öffnen, OLED-Helligkeit ändern und mit der PIN speichern. Bei HTTP 502 vom Proxy die Miner-IP in lan.env kontrollieren und von der VM `curl http://MINER-IP/api/stats` mit der tatsächlichen IP testen. Bei HTTP 403 nach dem Speichern den HTTPS-Hostnamen im Miner über die HTTP-IP prüfen.

## Optionale Messsteckdose für Watt und Ampere

Das Dashboard zeichnet lokal gemessene Hashrate, Chiptemperatur, Spannung am Akkuanschluss, WLAN-Signal, freien Heap, Share-Zähler und Blockvorlagen auf. Der Speicher reicht für 360 Messpunkte in zehn Sekunden Abstand. Die Stromdiagramme verwenden bei Bedarf eine separate Messsteckdose für den Miner mit Shelly Switch.GetStatus (etwa ein Shelly Plus Plug S mit lokal lesbarem Kanal 0). Watt und Ampere sind Messungen auf der Netzseite einschließlich Netzteil. Die Messgenauigkeit bei kleiner Last hängt vom Messgerät ab.

1. Von der Proxy-VM aus den Status der eigenen Steckdose abrufen, z. B. mit `curl 'http://STECKDOSEN-IP/rpc/Switch.GetStatus?id=0'`. Die Antwort muss apower bzw. current als Zahl enthalten. Das Beispiel setzt einen vom Proxy ohne Anmeldung lesbaren Status voraus.
2. Den Inhalt von meter.shelly.beispiel nach meter.caddy kopieren und die Beispiel-IP durch die IPv4-Adresse der eigenen Steckdose ersetzen. Bei mehreren Ausgängen den Kanal des Miners anpassen.
3. Bei der LAN-Installation `docker compose --env-file lan.env -f compose.lan.yaml up -d --force-recreate https` ausführen. Im öffentlichen DNS-01-Profil stattdessen `docker compose --env-file proxy.env up -d --force-recreate https` verwenden. Die Datenvolumes bleiben erhalten.
4. Über HTTPS das Dashboard öffnen. Der Browser fragt alle zehn Sekunden den festen, lesenden Pfad /meter/power ab. Der Stromverlauf beginnt beim Öffnen und endet beim Schließen. Messlücken bleiben leer. Der Miner legt hierfür keine Daten im Flash ab.

## Quellen

- https://www.rfc-editor.org/rfc/rfc8375
- https://caddyserver.com/docs/automatic-https
- https://shelly-api-docs.shelly.cloud/gen2/ComponentsAndServices/Switch/
