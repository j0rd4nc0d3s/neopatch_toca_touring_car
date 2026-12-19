param([Parameter(Mandatory)][string]$Image)
$ErrorActionPreference = 'Stop'
$root = Join-Path ([IO.Path]::GetTempPath()) ([guid]::NewGuid().ToString())
[IO.Directory]::CreateDirectory($root) | Out-Null
$script = "$PSScriptRoot/../installer/Extract-Music.ps1"
try {
    $bad = Join-Path $root 'bad.nrg'
    [IO.File]::WriteAllBytes($bad, [byte[]](1,2,3))
    $failed = $false
    try { & $script $bad $root } catch { $failed = $true }
    if (!$failed -or (Test-Path "$root/NeoPatch/Music")) { throw 'Invalid source accepted' }
    & $script $Image $root
    $files = @(Get-ChildItem "$root/NeoPatch/Music/*.wav" | Sort-Object Name)
    if ($files.Count -ne 5) { throw 'Missing tracks' }
    $dates = $files | ForEach-Object { $_.LastWriteTimeUtc.Ticks }
    & $script $Image $root
    $source = [IO.File]::OpenRead($Image)
    try {
        $offsets = @(369005088,403353696,459615888,512707584,572262576,627720384)
        for ($i=0;$i -lt 5;$i++) {
            $file = $files[$i]
            $file.Refresh()
            $len = $offsets[$i+1]-$offsets[$i]
            if ($file.Length -ne $len+44 -or $dates[$i] -ne $file.LastWriteTimeUtc.Ticks) { throw 'Length or cache' }
            $data = [IO.File]::ReadAllBytes($file.FullName)
            if ([BitConverter]::ToInt32($data,24) -ne 44100 -or [BitConverter]::ToInt32($data,40) -ne $len) { throw 'Header' }
            $pcm = New-Object byte[] $len
            $source.Position = $offsets[$i]
            if ($source.Read($pcm,0,$len) -ne $len) { throw 'Short read' }
            $hash = [Security.Cryptography.SHA256]::Create()
            if ([BitConverter]::ToString($hash.ComputeHash($pcm)) -ne [BitConverter]::ToString($hash.ComputeHash($data,44,$len))) { throw 'PCM' }
            $hash.Dispose()
            Write-Host "PASS $($file.Name) $len"
        }
    } finally { $source.Dispose() }
} finally { [IO.Directory]::Delete($root,$true) }
