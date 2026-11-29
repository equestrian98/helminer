#requires -Version 5.1
$ErrorActionPreference = 'Stop'
$ports = @([System.IO.Ports.SerialPort]::GetPortNames() | Sort-Object)
Write-Host 'Heltec V4 - Startmeldungen ueber USB lesen'
Write-Host 'Den Flasher und andere serielle Monitore zuerst schliessen.'
Write-Host ('Vorhandene COM-Ports: ' + ($ports -join ', '))
if (-not $ports.Count) { Write-Host 'Kein Port sichtbar. USB-Verbindung im Geraete-Manager pruefen.'; exit 1 }
$portName = (Read-Host 'COM-Port des Heltec, z. B. COM5').Trim().ToUpperInvariant()
if ($portName -notin $ports) { Write-Host 'Port fehlt in der Liste.'; exit 1 }

# Keep only boot, fault and OLED messages. Application configuration is omitted.
$keep = '^(ESP-ROM:|rst:|boot:|load:|entry |invalid header|waiting for download|Guru Meditation Error|Core [01] panic|Backtrace:|assert failed:|abort\(\) was called|Brownout detector|E \(\d+\) (boot|flash|esp_image|octal_psram|spiram)|Heltec V4 OLED:|NerdMiner v2 starting|SSD1306 128x64|Loading\.\.\.|Setup mode\.\.\.|Entered Configuration Mode)'
$port = [System.IO.Ports.SerialPort]::new($portName, 115200)
$port.DtrEnable = $false
$port.RtsEnable = $false
$deadline = [DateTime]::UtcNow.AddSeconds(40)
$opened = $false
$captured = [System.Collections.Generic.List[string]]::new()
$pending = ''
try {
    while ([DateTime]::UtcNow -lt $deadline) {
        try {
            if (-not $port.IsOpen) {
                $port.Open()
                if (-not $opened) { Write-Host 'Verbunden. Jetzt NUR RST kurz druecken. Erfassung laeuft 40 Sekunden.' }
                $opened = $true
            }
            $pending += $port.ReadExisting()
            $lines = $pending.Split([char]10)
            $pending = $lines[-1]
            for ($i = 0; $i -lt $lines.Length - 1; $i++) {
                $line = $lines[$i].Trim()
                if ($line -match $keep) {
                    Write-Host $line
                    if ($captured.Count -lt 500) { $captured.Add($line) }
                }
            }
            if ($pending.Length -gt 4096) { $pending = '' }
        } catch {
            if ($port.IsOpen) { try { $port.Close() } catch {} }
            $pending = ''
            Start-Sleep -Milliseconds 160
        }
        Start-Sleep -Milliseconds 40
    }
} finally { $port.Dispose() }

if (-not $captured.Count) {
    if (-not $opened) { Write-Host 'Port konnte nicht geoeffnet werden. Belegung und aktuelle COM-Nummer pruefen.' }
    else { Write-Host 'Keine eindeutige Startmeldung erfasst. Bitte OLED, Setup-WLAN und aktuelle COM-Nummer melden.' }
    exit 1
}
try {
    $file = Join-Path $PSScriptRoot ('Heltec-Start-' + (Get-Date -Format 'yyyyMMdd-HHmmss') + '.txt')
    $captured | Set-Content -LiteralPath $file -Encoding UTF8
    Write-Host "Protokoll: $file"
} catch { Write-Host 'Protokoll bitte direkt aus diesem Fenster kopieren.' }
