# The launcher must distinguish a diagnostic ZIP from a completed extraction.
$ErrorActionPreference = 'Stop'
$root = Join-Path ([IO.Path]::GetTempPath()) ([guid]::NewGuid().ToString())
$tools = Join-Path $root 'Herramientas'
try {
    [IO.Directory]::CreateDirectory($tools) | Out-Null
    [IO.Directory]::CreateDirectory((Join-Path $root 'Music')) | Out-Null
    Copy-Item -LiteralPath "$PSScriptRoot/../installer/Extract-CD.ps1" -Destination $tools
    $failed = $false
    try { & "$tools/Extract-CD.ps1" -Headless | Out-Null }
    catch { $failed = $_.Exception.Message -like '*Music ya existe*' }
    if (!$failed) { throw 'Launcher reported success after failure' }
    $zip = @(Get-ChildItem -LiteralPath $root -Filter '*.zip')
    if ($zip.Count -ne 1) { throw 'Expected one report' }
    $report = [IO.Compression.ZipFile]::OpenRead($zip[0].FullName)
    try {
        $reader = [IO.StreamReader]::new($report.GetEntry('Informe.txt').Open())
        try { if ($reader.ReadToEnd() -notmatch 'ERROR: Music ya existe') { throw 'Missing error' } }
        finally { $reader.Dispose() }
    } finally { $report.Dispose() }
    Write-Host PASS
} finally { [IO.Directory]::Delete($root,$true) }
