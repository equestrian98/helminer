#requires -Version 5.1
$ErrorActionPreference = 'Stop'
try {
    $root = Split-Path -Parent $PSScriptRoot
    $tool = Join-Path $PSScriptRoot 'esptool.exe'
    $image = Join-Path $root 'Firmware/HelMiner-V3.2-FN8-factory.bin'
    if ((Get-FileHash -LiteralPath $tool -Algorithm SHA256).Hash -ne '069db0f1e4d8f929f36d0f60243499eb670626c03a686376728998aaaad2f664' -or
        (Get-FileHash -LiteralPath $image -Algorithm SHA256).Hash -ne '1240eb9ec131e8cdb0bd080489a83ae9c8160a2475c73864b62bfce91b39bf60') { throw 'Paket unvollstaendig oder veraendert.' }
    Write-Host 'HelMiner 10 | Erstinstallation ausschliesslich auf Heltec WiFi LoRa 32 V3.2 / ESP32-S3FN8.'
    $ports = @([IO.Ports.SerialPort]::GetPortNames())
    Write-Host ('COM-Ports: ' + ($ports -join ', '))
    $port = (Read-Host 'COM-Port des V3.2').Trim().ToUpperInvariant()
    if ($port -notmatch '^COM[0-9]+$' -or $port -notin $ports) { throw 'COM-Port nicht verfuegbar.' }
    $lines = & $tool --chip esp32s3 --port $port --baud 115200 --after no_reset --no-stub flash_id
    $code = $LASTEXITCODE
    $lines | ForEach-Object { Write-Host $_ }
    $report = $lines -join "`n"
    if ($code -ne 0 -or $report -notmatch '(?m)^Chip is ESP32-S3\b' -or
        $report -notmatch '(?m)^Detected flash size:\s*8MB\s*$' -or
        $report -notmatch '(?m)^Features:[^\r\n]*Embedded Flash 8MB\b' -or
        $report -match 'Embedded PSRAM') { throw 'Chip passt nicht zum V3.2-FN8-Profil. Abbruch.' }
    Write-Host 'Platinenaufdruck V3.2 pruefen. Das Factory-Image ueberschreibt Bootloader, Partitionstabelle, NVS und Anwendung.'
    if ((Read-Host 'Zum Ueberschreiben V3.2 INSTALLIEREN eingeben') -cne 'V3.2 INSTALLIEREN') { Write-Host 'Abgebrochen. RST kurz druecken.'; exit 0 }
    & $tool --chip esp32s3 --port $port --baud 460800 --before no_reset --after hard_reset write_flash 0x0 $image
    if ($LASTEXITCODE -ne 0) { throw 'Schreiben oder Verifizieren fehlgeschlagen.' }
    Write-Host 'Verifiziert. Bei Bedarf RST kurz druecken, mit NerdMinerAP verbinden und WLAN/Pool einrichten.'
    exit 0
} catch { Write-Host ('Fehler: ' + $_.Exception.Message) -ForegroundColor Red; exit 1 }
