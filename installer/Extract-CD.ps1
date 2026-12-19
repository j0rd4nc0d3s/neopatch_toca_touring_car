param([switch]$Headless)
$ErrorActionPreference = 'Stop'
Add-Type -AssemblyName System.IO.Compression.FileSystem
$root = Split-Path -LiteralPath $PSScriptRoot
$dest = Join-Path $root 'Music'
$target = Join-Path $root ('ENVIAR-M4-' + (Get-Date -Format 'yyyyMMdd-HHmmssfff') + '.zip')
$zip = [IO.Compression.ZipFile]::Open(("$target.partial"),'Create')
$writer = [IO.StreamWriter]::new($zip.CreateEntry('Informe.txt').Open())
$failure = $null
$stage = $null
function Note([string]$s) { $writer.WriteLine($s); Write-Host $s }
try {
    if (Test-Path -LiteralPath $dest) { throw 'Music ya existe. Se conserva sin modificar. Usa una carpeta nueva para repetir.' }
    $drives = @([IO.DriveInfo]::GetDrives() | Where-Object { $_.DriveType -eq 'CDRom' })
    $letters = @()
    $reader = Join-Path $PSScriptRoot 'cd_extract.exe'
    Note "M4.2 - Unidades opticas: $($drives.Count)"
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
    $sizes = @(34348608,56262192,53091696,59554992,55457808)
    $tracks = foreach ($t in 2..6) {
        $name = 'track{0:D2}.wav' -f $t
        $file = Get-Item -LiteralPath (Join-Path $stage $name)
        if ($file.Length -ne ($sizes[$t-2]+44) -and !($t -eq 6 -and $file.Length -eq (55460160+44))) { throw "Longitud incorrecta: $name" }
        $hash = (Get-FileHash -LiteralPath $file.FullName -Algorithm SHA256).Hash
        Note "$name SHA256=$hash"
        [pscustomobject]@{Name=$name;Hash=$hash;Size=$file.Length}
    }
    @{version=1;source='CDDA';tracks=$tracks} | ConvertTo-Json -Depth 4 |
        Set-Content -LiteralPath (Join-Path $stage 'manifest.json') -Encoding ASCII
    [IO.Directory]::Move($stage,$dest)
    $stage = $null
    Note 'OK. Cinco pistas en Music. Puedes retirar el disco y ejecutar 2-JUGAR.bat.'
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
