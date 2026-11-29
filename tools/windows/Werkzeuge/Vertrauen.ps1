#requires -Version 5.1
$ErrorActionPreference = 'Stop'
Add-Type -AssemblyName System.Windows.Forms
$picker = New-Object System.Windows.Forms.OpenFileDialog
$picker.Filter = 'HelMiner-Stammzertifikat (*.crt)|*.crt'
$picker.Title = 'Das vom eigenen HelMiner heruntergeladene Stammzertifikat auswählen'
if ($picker.ShowDialog() -ne 'OK') { exit }
$cert = New-Object System.Security.Cryptography.X509Certificates.X509Certificate2($picker.FileName)
if ($cert.Subject -notmatch '^CN=helminer-[0-9a-f]{6} Local Root$' -or $cert.Subject -ne $cert.Issuer) { throw 'Unerwartetes Zertifikat.' }
$sha = [Security.Cryptography.SHA256]::Create()
try { $digest = [BitConverter]::ToString($sha.ComputeHash($cert.RawData)).Replace('-','') } finally { $sha.Dispose() }
Write-Host 'Am eigenen OLED auf der Seite Heimnetz-IP die 16 Zeichen nach CA ablesen.'
$matchId = (Read-Host 'CA-Kennung direkt vom OLED').Trim().ToUpperInvariant()
if ($matchId -notmatch '^[A-F0-9]{16}$' -or $matchId -ne $digest.Substring(0,16)) { throw 'Die Kennung stimmt nicht mit dem Gerät überein.' }
Write-Host ('Geprüft: ' + $cert.Subject)
Write-Host ('SHA-256: ' + $digest)
if ((Read-Host 'Für dieses Windows-Konto vertrauen? Zum Bestätigen JA eingeben') -cne 'JA') { exit }
$store = New-Object System.Security.Cryptography.X509Certificates.X509Store('Root','CurrentUser')
try { $store.Open('ReadWrite'); $store.Add($cert) } finally { $store.Close() }
Write-Host 'Stammzertifikat installiert. Jetzt im HelMiner Geräte-HTTPS einschalten.'
