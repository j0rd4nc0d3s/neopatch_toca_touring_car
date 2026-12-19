param([switch]$Headless)
$ErrorActionPreference = 'Stop'
Add-Type -AssemblyName System.IO.Compression.FileSystem
$root = Split-Path -LiteralPath $PSScriptRoot
$target = Join-Path $root ('ENVIAR-M3-' + (Get-Date -Format 'yyyyMMdd-HHmmssfff') + '.zip')
$zip = [IO.Compression.ZipFile]::Open($target,'Create')
try {
    $writer = [IO.StreamWriter]::new($zip.CreateEntry('Informe.txt').Open())
    try {
        Write-Host 'Leyendo las unidades de CD. Espera sin retirar el disco...'
        & (Join-Path $PSScriptRoot 'cd_probe.exe') | ForEach-Object {
            $writer.WriteLine($_)
            if ($_ -match '^(drive=|sampling track=|stable TOC|drives=)') { Write-Host $_ }
        }
        $writer.WriteLine("Exit=$LASTEXITCODE")
    } catch { $writer.WriteLine("ERROR: $($_.Exception.Message)") }
    finally { $writer.Dispose() }
} finally { $zip.Dispose() }
if ($Headless) { return $target }
Write-Host "Envia $target"
Start-Process explorer.exe -ArgumentList ('/select,"' + $target + '"')
