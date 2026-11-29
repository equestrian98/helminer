#requires -Version 5.1
$ErrorActionPreference = 'Stop'
$ports = @([IO.Ports.SerialPort]::GetPortNames())
Write-Host ('USB-COM-Ports: ' + ($ports -join ', '))
$name = (Read-Host 'COM-Port des eigenen Miners').Trim().ToUpperInvariant()
if ($name -notin $ports) { throw 'Unbekannter COM-Port.' }
$serial = New-Object IO.Ports.SerialPort $name,115200,'None',8,'One'
try {
    $serial.DtrEnable = $true
    $serial.Open()
    Write-Host 'Am OLED die aktuelle Web-PIN mit PRG aufrufen.'
    $pin = Read-Host 'Sechsstellige Geräte-PIN'
    if ($pin -notmatch '^[0-9]{6}$') { throw 'Sechs Ziffern erforderlich.' }
    $serial.DiscardInBuffer()
    $serial.WriteLine("HELMINER WEB RESET $pin")
    $serial.ReadTimeout=500
    $until=[DateTime]::UtcNow.AddSeconds(8)
    while ([DateTime]::UtcNow -lt $until) {
        try { if ($serial.ReadLine().Contains('HELMINER WEB RESET OK')) { Write-Host 'Webzugang zurückgesetzt. Nach dem Neustart HTTP öffnen.'; return } }
        catch [TimeoutException] {}
    }
    throw 'Keine Bestätigung. COM-Port und aktuelle OLED-PIN prüfen.'
} finally { if ($serial.IsOpen) { $serial.Close() } }
