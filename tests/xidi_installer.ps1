param([string]$SourceDll)
$ErrorActionPreference = 'Stop'
. "$PSScriptRoot/../installer/Install-Xidi.ps1"
function Say($s) { Write-Verbose $s }
function Warn($s) { Write-Verbose $s }
function Ask-YesNo { return $replace }
function Pick-File { return '' }
function Check($ok) { if (-not $ok) { throw "Failed at $($MyInvocation.ScriptLineNumber)" } }
$dir = Join-Path ([IO.Path]::GetTempPath()) ([Guid]::NewGuid().ToString())
$profilePath = "$PSScriptRoot/../installer/xidi/Xidi.ini"
[void][IO.Directory]::CreateDirectory($dir)
try {
    $cfg = Join-Path $dir Xidi.ini
    $dll = Join-Path $dir Xidi.32.dll
    $replace = $false
    $DryRun = $false
    Check (!(Install-Xidi '' $profilePath $dir))
    Check (!(Install-Xidi $profilePath $profilePath $dir))
    if ($SourceDll) {
        $DryRun = $true
        Check (Install-Xidi $SourceDll $profilePath $dir)
        Check (!(Test-Path $dll))
        $DryRun = $false
        [IO.File]::WriteAllText("$dir/winmm.dll",'other')
        Check (!(Install-Xidi $SourceDll $profilePath $dir))
        [IO.File]::Delete("$dir/winmm.dll")
        $SourceDll = (Resolve-Path -LiteralPath $SourceDll).ProviderPath
        Push-Location (Split-Path -Parent $SourceDll)
        try { Check (Install-Xidi (Split-Path -Leaf $SourceDll) $profilePath $dir) }
        finally { Pop-Location }
        Check ((Get-FileHash $dll).Hash -eq (Get-FileHash $SourceDll).Hash)
        [IO.File]::WriteAllText($cfg,'custom')
        Check (Install-Xidi '' $profilePath $dir)
        Check ((Get-Content $cfg) -eq 'custom')
        $replace = $true
        Check (Install-Xidi '' $profilePath $dir)
        Check ((Get-FileHash $cfg).Hash -eq (Get-FileHash $profilePath).Hash)
        Check ((Get-Content "$cfg.bak.*") -eq 'custom')
    }
    'Xidi installer OK'
} finally { [IO.Directory]::Delete($dir,$true) }
