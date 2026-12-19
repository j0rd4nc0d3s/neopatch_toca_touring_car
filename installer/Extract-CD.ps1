# Music sources: 1 original CD (or a virtual drive with audio), 2 disc image (NRG, CUE/BIN, ISO is refused
# with an explanation), 3 a folder of WAVs ripped earlier. Every source goes through cd_extract.exe, which
# checks the TOCA layout and the reference fingerprints before writing. The report never contains audio or paths.
# -Root is the folder that receives Music and the report (the installer passes <game>\NeoPatch).
param([switch]$Headless, [ValidateSet('','CD','Image','Wav')][string]$Mode = '', [string]$Source, [string]$Root)
$ErrorActionPreference = 'Stop'
Add-Type -AssemblyName System.IO.Compression.FileSystem
$root = if ($Root) { $Root } else { Split-Path -LiteralPath $PSScriptRoot }
[IO.Directory]::CreateDirectory($root) | Out-Null
$dest = Join-Path $root 'Music'
$target = Join-Path $root ('informe-musica-' + (Get-Date -Format 'yyyyMMdd-HHmmssfff') + '.zip')
$zip = [IO.Compression.ZipFile]::Open(("$target.partial"),'Create')
$writer = [IO.StreamWriter]::new($zip.CreateEntry('Informe.txt').Open())
$failure = $null
$stage = $null
function Note([string]$s) { $writer.WriteLine($s); Write-Host $s }
try {
    if (Test-Path -LiteralPath $dest) { throw 'Music ya existe. Se conserva sin modificar. Usa una carpeta nueva para repetir.' }
    $reader = Join-Path $PSScriptRoot 'cd_extract.exe'
    if (!$Mode) {
        Write-Host ''
        Write-Host 'Recuperar la musica original de TOCA'
        Write-Host '  1. CD original (o unidad virtual con pistas de audio)'
        Write-Host '  2. Imagen de disco (NRG, CUE/BIN)'
        Write-Host '  3. Carpeta con las pistas en WAV'
        $choice = (Read-Host 'Elige 1, 2 o 3').Trim()
        $picked = @{'1'='CD';'2'='Image';'3'='Wav'}[$choice]
        if (!$picked) { throw 'Opcion no valida' }
        $Mode = $picked
    }
    Note "M5 - Origen: $Mode"
    if ($Mode -ne 'CD') {
        if (!$Source) {
            Add-Type -AssemblyName System.Windows.Forms
            if ($Mode -eq 'Image') {
                $pick = New-Object System.Windows.Forms.OpenFileDialog
                $pick.Title = 'Selecciona la imagen de TOCA (el .cue si es BIN/CUE)'
                $pick.Filter = 'Imagenes de disco|*.nrg;*.cue;*.iso|Todos los archivos|*.*'
                if ($pick.ShowDialog() -ne 'OK') { throw 'Cancelado' }
                $Source = $pick.FileName
            } else {
                $pick = New-Object System.Windows.Forms.FolderBrowserDialog
                $pick.Description = 'Carpeta con las cinco pistas WAV (44100 Hz, 16 bits, estereo)'
                if ($pick.ShowDialog() -ne 'OK') { throw 'Cancelado' }
                $Source = $pick.SelectedPath
            }
        }
        $Source = (Resolve-Path -LiteralPath $Source -ErrorAction Stop).ProviderPath
        Note ('Tipo: ' + $(if ($Mode -eq 'Wav') { 'carpeta' } else { [IO.Path]::GetExtension($Source).ToUpperInvariant() }))
        $tmp = Join-Path $root ('extraccion-' + [guid]::NewGuid().ToString('N'))
        New-Item -ItemType Directory -Path $tmp | Out-Null
        $stage = $tmp
        $flag = if ($Mode -eq 'Wav') { '--wav' } else { '--image' }
        Push-Location -LiteralPath $stage
        try {
            & $reader $flag $Source | ForEach-Object { Note $_ }
            if ($LASTEXITCODE -ne 0) { throw "No se ha podido extraer la musica. Codigo $LASTEXITCODE" }
        } finally { Pop-Location }
    } else {
        $drives = @([IO.DriveInfo]::GetDrives() | Where-Object { $_.DriveType -eq 'CDRom' })
        $letters = @()
        Note "Unidades opticas: $($drives.Count)"
        for ($pass=1; $pass -le 3; $pass++) {
            if ($pass -gt 1) {
                Note 'Esperando a que el lector reconozca el disco...'
                Start-Sleep -Seconds 2
            }
            foreach ($drive in $drives) {
                $id = $drive.Name.Substring(0,1)
                Note "Comprobando lector $id"
                & $reader $id --check | ForEach-Object { Note $_ }
                if ($LASTEXITCODE -eq 0) { $letters += $id }
            }
            if ($letters.Count -or !$drives.Count) { break }
        }
        if (!$letters.Count) { throw 'Ninguna unidad ha devuelto la tabla de pistas esperada. Consulta Informe.txt.' }
        $letter = $letters[0]
        if ($letters.Count -gt 1) {
            $letter = (Read-Host "Letra del lector con TOCA ($($letters -join ', '))").Trim().TrimEnd(':').ToUpperInvariant()
            if ($letters -notcontains $letter) { throw 'Unidad no valida' }
        }
        Note "Lector $letter. No retires el CD hasta que termine."
        $tmp = Join-Path $root ('extraccion-' + [guid]::NewGuid().ToString('N'))
        New-Item -ItemType Directory -Path $tmp | Out-Null
        $stage = $tmp
        Push-Location -LiteralPath $stage
        try {
            & $reader $letter | ForEach-Object { Note $_ }
            if ($LASTEXITCODE -ne 0) { throw "Lectura incompleta. Codigo $LASTEXITCODE" }
        } finally { Pop-Location }
    }
    $sizes = @(34348608,56262192,53091696,59554992,55457808)
    $tracks = foreach ($t in 2..6) {
        $name = 'track{0:D2}.wav' -f $t
        $file = Get-Item -LiteralPath (Join-Path $stage $name)
        if ($file.Length -ne ($sizes[$t-2]+44) -and !($t -eq 6 -and $file.Length -eq (55460160+44))) { throw "Longitud incorrecta: $name" }
        $hash = (Get-FileHash -LiteralPath $file.FullName -Algorithm SHA256).Hash
        Note "$name SHA256=$hash"
        [pscustomobject]@{Name=$name;Hash=$hash;Size=$file.Length}
    }
    $kind = if ($Mode -eq 'CD') { 'CDDA' } elseif ($Mode -eq 'Wav') { 'WAV' } else { 'IMAGE' }
    @{version=1;source=$kind;tracks=$tracks} | ConvertTo-Json -Depth 4 |
        Set-Content -LiteralPath (Join-Path $stage 'manifest.json') -Encoding ASCII
    [IO.Directory]::Move($stage,$dest)
    $stage = $null
    Note 'OK. Cinco pistas en Music. Si usaste el CD puedes retirarlo.'
} catch {
    $failure = $_.Exception.Message
    Note "ERROR: $failure (linea $($_.InvocationInfo.ScriptLineNumber))"
}
finally {
    $writer.Dispose()
    $zip.Dispose()
    [IO.File]::Move("$target.partial",$target)
    if ($stage) { Remove-Item -LiteralPath $stage -Recurse -Force -ErrorAction Continue }
}
if ($failure) {
    Write-Host "No se han extraido pistas. Informe: $target" -ForegroundColor Yellow
    if ($Headless) { throw $failure }
    exit 1
}
if ($Headless) { return $target }
Start-Process explorer.exe -ArgumentList ('/select,"' + $target + '"')
