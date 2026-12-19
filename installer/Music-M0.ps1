# M0 or M2. Use a disposable working directory and collect logs automatically.
param([string]$GameDir, [switch]$Headless, [switch]$LocalMusic, [string]$Image, [switch]$FromCD)
$ErrorActionPreference = 'Stop'
Add-Type -AssemblyName System.IO.Compression.FileSystem
if (!$GameDir) {
    Add-Type -AssemblyName System.Windows.Forms
    $pick = New-Object System.Windows.Forms.OpenFileDialog
    $pick.Title = 'Selecciona tourcars.exe en tu instalacion habitual'
    $pick.Filter = 'TOCA|tourcars.exe'
    if ($pick.ShowDialog() -ne 'OK') { return }
    $GameDir = Split-Path -LiteralPath $pick.FileName
}
$phase = if ($FromCD) { 'M4-JUEGO' } elseif ($LocalMusic) { 'M2' } else { 'M0' }
if ($LocalMusic -and !$Image) {
    $Image = Join-Path (Split-Path -LiteralPath $PSScriptRoot) 'TOCA.nrg'
    if (!(Test-Path -LiteralPath $Image -PathType Leaf)) {
        Add-Type -AssemblyName System.Windows.Forms
        $disc = New-Object System.Windows.Forms.OpenFileDialog
        $disc.Title = 'Selecciona la imagen original TOCA.nrg (sin montar)'
        $disc.Filter = 'TOCA NRG|*.nrg'
        if ($disc.ShowDialog() -ne 'OK') { return }
        $Image = $disc.FileName
    }
}
$target = Join-Path (Split-Path -LiteralPath $PSScriptRoot) ("ENVIAR-$phase-" + (Get-Date -Format 'yyyyMMdd-HHmmssfff') + '.zip')
$zip = [IO.Compression.ZipFile]::Open($target,'Create')
$work = $null
$notes = @("NeoPatch $phase")
try {
    $exe = Join-Path $GameDir 'tourcars.exe'
    if ((Get-FileHash -LiteralPath $exe -Algorithm SHA256).Hash -ne '8ce25f70a2cb7b24be7235ffd61ed5e1b2306fb6700cec9c9c4691948b1edfba') {
        throw 'Se necesita tourcars.exe 1.1a'
    }
    $tmp = Join-Path ([IO.Path]::GetTempPath()) ('TOCA-M0-' + [guid]::NewGuid().ToString('N').Substring(0,12))
    New-Item -ItemType Directory -Path $tmp -ErrorAction Stop | Out-Null
    $work = $tmp
    foreach ($folder in 'DATA','FE','Speech','Video') {
        & robocopy.exe (Join-Path $GameDir $folder) (Join-Path $work $folder) /E /XJ /R:0 /W:0 /NFL /NDL /NJH /NJS | Out-Host
        if ($LASTEXITCODE -ge 8) { throw "Error copiando $folder" }
    }
    foreach ($name in 'tourcars.exe','mss32.dll','dsetup.dll','DDraw.dll','D3DImm.dll','dgVoodoo.conf','3ddriver.txt','TOURCARS.CFG') {
        $src = Join-Path $GameDir $name
        if (Test-Path -LiteralPath $src -PathType Leaf) { Copy-Item -LiteralPath $src -Destination $work }
    }
    foreach ($name in 'dinput.dll','toca_fix.ini') {
        Copy-Item -LiteralPath (Join-Path $PSScriptRoot $name) -Destination $work
    }
    $notes += 'CD-ROM: ' + (@([IO.DriveInfo]::GetDrives() | Where-Object { $_.DriveType -eq 'CDRom' }).Count)
    if ($FromCD) {
        $music = Join-Path (Split-Path -LiteralPath $PSScriptRoot) 'Music'
        $manifest = Get-Content -LiteralPath (Join-Path $music 'manifest.json') -Raw | ConvertFrom-Json
        $local = Join-Path $work 'NeoPatch/Music'
        [IO.Directory]::CreateDirectory($local) | Out-Null
        foreach ($t in 2..6) {
            $name = 'track{0:D2}.wav' -f $t
            $path = Join-Path $music $name
            $entry = @($manifest.tracks | Where-Object { $_.Name -eq $name })
            if ($entry.Count -ne 1 -or $entry[0].Hash -ne (Get-FileHash -LiteralPath $path -Algorithm SHA256).Hash) {
                throw "Pista modificada o ausente: $name"
            }
            Copy-Item -LiteralPath $path -Destination $local
        }
        $notes += 'CD WAV OK'
    } elseif ($LocalMusic) {
        Write-Host 'Verificando imagen y extrayendo las cinco pistas...'
        & (Join-Path $PSScriptRoot 'Extract-Music.ps1') -Image $Image -GameDir $work
        $notes += 'Extraccion completada'
    }
    Write-Host 'No cierres la consola. Sal del juego desde el menu.'
    $proc = Start-Process -FilePath (Join-Path $work 'tourcars.exe') -WorkingDirectory $work -ArgumentList '"." "." 0' -Wait -PassThru
    $notes += "Salida: $($proc.ExitCode)"
} catch {
    $notes += "ERROR: $($_.Exception.Message)"
} finally {
    if ($work) {
        try {
            foreach ($name in 'toca_portio.log','toca_portio_summary.log','toca_files.log') {
                $path = Join-Path $work $name
                if (Test-Path -LiteralPath $path -PathType Leaf) {
                    [IO.Compression.ZipFileExtensions]::CreateEntryFromFile($zip,$path,$name) | Out-Null
                }
            }
        } catch { $notes += "Error de registro: $($_.Exception.Message)" }
        for ($i=0;$i -lt 3;$i++) {
            try { Remove-Item -LiteralPath $work -Force -Recurse -ErrorAction Stop; break }
            catch {
                if ($i -eq 2) { $notes += "Pendiente: $work $($_.Exception.Message)" }
                else { Start-Sleep -Milliseconds 500 }
            }
        }
    }
    try {
        $writer = [IO.StreamWriter]::new($zip.CreateEntry('Informe.txt').Open())
        try { $writer.WriteLine(($notes -join "`r`n")) } finally { $writer.Dispose() }
    } finally { $zip.Dispose() }
}
if ($Headless) { return $target }
Start-Process explorer.exe -ArgumentList ('/select,"' + $target + '"')
