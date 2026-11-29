#requires -Version 5.1
$ErrorActionPreference = 'Stop'

function Get-HeltecVariant([string]$probe) {
    if ($probe -notmatch '(?m)^Chip is ESP32-S3\b' -or
        $probe -notmatch '(?m)^Detected flash size:\s*16MB\s*$') {
        throw 'Erwartet wird ein ESP32-S3 mit 16 MB Flash.'
    }
    if ($probe -match '(?m)^Features:[^\r\n]*Embedded PSRAM 2MB\b') { return 'R2' }
    if ($probe -match '(?m)^Features:[^\r\n]*Embedded PSRAM 8MB\b') { return 'R8' }
    throw 'Der Chip meldet keine eindeutig erkennbare R2- oder R8-Variante.'
}

function Test-FileDigest([string]$path, [string]$expected) {
    if ((Get-FileHash -LiteralPath $path -Algorithm SHA256).Hash -ne $expected) {
        throw "SHA-256 stimmt nicht: $path. Bitte das ZIP erneut entpacken."
    }
}

try {
    $root = Split-Path -Parent $PSScriptRoot
    $tool = Join-Path $PSScriptRoot 'esptool.exe'
    Test-FileDigest $tool '069db0f1e4d8f929f36d0f60243499eb670626c03a686376728998aaaad2f664'

    Write-Host 'HelMiner 10 | Heltec WiFi LoRa 32 V4 | USB-Update'
    Write-Host 'Heltec per USB-Datenkabel verbinden. Browser-Flasher und serielle Monitore schliessen.'
    $ports = @([IO.Ports.SerialPort]::GetPortNames() | Sort-Object)
    if ($ports.Count -eq 0) { throw 'Kein COM-Port gefunden.' }
    Write-Host ('Vorhandene Anschluesse: ' + ($ports -join ', '))
    $port = (Read-Host 'COM-Port des Heltec eingeben, z. B. COM5').Trim().ToUpperInvariant()
    if ($port -notmatch '^COM[0-9]+$' -or $port -notin $ports) {
        throw 'Dieser COM-Port steht nicht in der Liste.'
    }

    # Leave the ROM loader running so the same native USB port can be reused.
    Write-Host "Lese Chip und Speicher auf $port ..."
    $probeLines = & $tool --chip esp32s3 --port $port --baud 115200 --after no_reset --no-stub flash_id
    $probeResult = $LASTEXITCODE
    $probeLines | ForEach-Object { Write-Host $_ }
    if ($probeResult -ne 0) { throw 'Chip-Erkennung fehlgeschlagen.' }
    $variant = Get-HeltecVariant ($probeLines -join "`n")
    $firmware = Join-Path $root "Firmware/Heltec-V4-$variant.bin"
    $hashes = @{
        R2 = '329fb731556279ad75f519105f6c92b88fc624ca22ef1a59b24cec73cd0ed4e9'
        R8 = '9df2b9b5a3495b4309578d6c4488c077d2634685a0538a876f54cfdaf66e45b0'
    }
    Test-FileDigest $firmware $hashes[$variant]
    $table = Join-Path $root 'Firmware/partitions.bin'
    Test-FileDigest $table 'aaae2888c5a6a348004b5b436f47abb25ae32e72d9003902955a998eda723edd'
    Write-Host 'Vergleiche die Partitionstabelle mit der vorherigen Heltec-Installation ...'
    & $tool --chip esp32s3 --port $port --baud 115200 --before no_reset --after no_reset --no-stub verify_flash 0x8000 $table
    if ($LASTEXITCODE -ne 0) { throw 'Die Partitionstabelle konnte nicht bestaetigt werden. Update abgebrochen. RST druecken.' }
    Write-Host ""
    Write-Host "Erkannter Chip: ESP32-S3$variant. Bitte den Platinenaufdruck Heltec WiFi LoRa 32 V4 kontrollieren."
    Write-Host "Das Update ersetzt die Anwendung auf $port. Bootloader und Einstellungsbereiche bleiben erhalten."
    if ((Read-Host 'Zum Aktualisieren UPDATE eingeben, mit Enter abbrechen') -cne 'UPDATE') {
        Write-Host 'Abgebrochen. RST kurz druecken, um die vorhandene Firmware zu starten.'
        exit 0
    }

    & $tool --chip esp32s3 --port $port --baud 460800 --before no_reset --after no_reset write_flash 0x10000 $firmware
    if ($LASTEXITCODE -ne 0) {
        throw 'Flashen oder Verifizieren fehlgeschlagen. Den Vorgang erneut ausfuehren.'
    }
    Write-Host 'Firmware geschrieben und verifiziert. Jetzt RST ohne gedrueckte PRG-Taste kurz druecken.'
    Write-Host 'Dashboard: Vom Durchlauf PRG zweimal einzeln druecken. Im Heimnetz http:// gefolgt von der OLED-IP oeffnen.'
    exit 0
} catch {
    Write-Host ("Fehler: " + $_.Exception.Message) -ForegroundColor Red
    Write-Host 'Bei USB-Problemen PRG/BOOT halten, RST kurz druecken, PRG loslassen.'
    Write-Host 'Danach den Installer neu starten und den jetzt angezeigten COM-Port waehlen.'
    exit 1
}
