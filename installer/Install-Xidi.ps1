# Optional step of Install-TocaFix.ps1. Validate the exact tested Win32 build
# without loading a third-party library in the installer.
function Install-Xidi([string]$SourceDll, [string]$Profile, [string]$Destination) {
    $expected = '771c991cfbf7d02dc58eb1a83ca39a68b1a029446cfef1f8875150de6aca38a8'
    $dll = Join-Path $Destination 'Xidi.32.dll'
    $cfg = Join-Path $Destination 'Xidi.ini'
    foreach ($proxy in 'winmm.dll','dinput8.dll') {
        if (Test-Path -LiteralPath (Join-Path $Destination $proxy)) {
            Warn "Otro proxy presente ($proxy). Se conserva la configuracion anterior de Xidi."
            return $false
        }
    }
    if (-not $SourceDll -and (Test-Path -LiteralPath $dll -PathType Leaf) -and
        (Get-FileHash -LiteralPath $dll -Algorithm SHA256).Hash -eq $expected) {
        $SourceDll = $dll
    }
    if (-not $SourceDll) {
        $SourceDll = Pick-File 'Selecciona Win32\Xidi.32.dll de Xidi v5.0.0' 'Xidi Win32|Xidi.32.dll'
    }
    if (-not $SourceDll) { return $false }
    if (-not (Test-Path -LiteralPath $SourceDll -PathType Leaf) -or
        (Get-FileHash -LiteralPath $SourceDll -Algorithm SHA256).Hash -ne $expected) {
        Warn 'Se requiere la copia original de Xidi v5.0.0 Win32\Xidi.32.dll.'
        return $false
    }
    if (-not (Test-Path -LiteralPath $Profile -PathType Leaf)) {
        Warn 'Falta xidi\Xidi.ini en el paquete.'
        return $false
    }
    $SourceDll = (Resolve-Path -LiteralPath $SourceDll).ProviderPath
    $Profile = (Resolve-Path -LiteralPath $Profile).ProviderPath
    $pending = [ordered]@{}
    foreach ($target in $dll,$cfg) {
        $file = if ($target -eq $dll) { $SourceDll } else { $Profile }
        if (Test-Path -LiteralPath $target) {
            if (-not (Test-Path -LiteralPath $target -PathType Leaf)) { return $false }
            if ((Get-FileHash -LiteralPath $target).Hash -eq (Get-FileHash -LiteralPath $file).Hash) { continue }
            if (-not (Ask-YesNo "Reemplazar $target con copia de seguridad?" $false)) {
                if ($target -eq $dll) { return $false }
                Say 'Se conserva tu Xidi.ini personalizado.'
                continue
            }
        }
        $pending[$target] = $file
    }
    $restore = @{}
    try {
        foreach ($target in $pending.Keys) {
            if ($DryRun) { Say "  [dry-run] copiar $($pending[$target]) -> $target"; continue }
            $bak = $null
            if (Test-Path -LiteralPath $target) {
                $bak = "$target.bak.$([Guid]::NewGuid().ToString('N'))"
                [IO.File]::Copy($target,$bak)
                Say "  copia: $bak"
            }
            $restore[$target] = $bak
            [IO.File]::Copy($pending[$target],$target,($null -ne $bak))
            if ($target -eq $dll -and (Get-FileHash -LiteralPath $target).Hash -ne $expected) {
                throw 'La copia de Xidi no coincide con la original.'
            }
            Say "  instalado: $target"
        }
    } catch {
        foreach ($target in $restore.Keys) {
            if ($restore[$target]) { [IO.File]::Copy($restore[$target],$target,$true) }
            else { [IO.File]::Delete($target) }
        }
        Warn "No se pudo instalar Xidi. $_"
        return $false
    }
    return $true
}
