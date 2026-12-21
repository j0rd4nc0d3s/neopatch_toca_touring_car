<#
.SYNOPSIS
  TOCA Touring Car Championship - instalador de la correccion para Windows 10/11 (toca-fix).

.DESCRIPTION
  Pasos (cada uno pide confirmacion):
    1. Localiza el juego ya instalado (tourcars.exe). Si no esta, se cancela.
    2. Pide el origen: CD-ROM original o ISO montada.
    3. Copia SOLO lo que falta (DATA, fe, help, Video, voces del idioma elegido, DLL).
       Nunca sobrescribe un fichero existente (asi no se deshace un parche).
    4. Aplica el parche 1.1a (lo aporta el usuario; no se distribuye aqui).
    5. Instala dinput.dll (emulador de puertos VGA), opcionalmente la musica original (desde tu CD,
       una imagen NRG/CUE o una carpeta de WAV, con Extract-CD.ps1), pregunta por las mejoras
       (16:9, 60 FPS, lluvia, distancia, detalle de rivales) y escribe toca_fix.ini.
       Por defecto propone los valores que ya tenga toca_fix.ini o, si no existen, los recomendados.
       Las opciones por las que no pregunta se conservan.
  Los ficheros y carpetas se eligen con una ventana del Explorador, sin escribir rutas.
    6. Crea un acceso directo con el icono del juego (y opcionalmente en el escritorio).
  dgVoodoo es un paso manual: este script no lo toca, pero las mejoras graficas lo necesitan.

  Siempre que se vaya a REEMPLAZAR un fichero se pregunta si se quiere copia (.bak). Por defecto: SI.

.PARAMETER Yes      Acepta las respuestas por defecto (no interactivo). Lo necesario se da por parametros.
                    Las mejoras toman el valor de toca_fix.ini o el recomendado; la musica no se extrae sin -Music.
.PARAMETER DryRun   Muestra lo que haria sin copiar ni modificar nada.
#>
[CmdletBinding()]
param(
    [string]$GameExe,
    [string]$Source,
    [string[]]$Languages,
    [string]$PatchExe,
    [string]$DllPath,
    [ValidateSet('ask','yes','no')][string]$Discless = 'ask',
    [ValidateSet('ask','yes','no')][string]$DesktopShortcut = 'ask',
    [string]$CdDrive,
    [ValidateSet('ask','no','CD','Image','Wav')][string]$Music = 'ask',
    [string]$MusicSource,
    [switch]$SkipPatch,
    [switch]$Yes,
    [switch]$DryRun,
    [string]$XidiPath
)

$ErrorActionPreference = 'Stop'
$script:Stamp = Get-Date -Format 'yyyyMMdd-HHmmss'

# ----------------------------------------------------------------- helpers ---
function Say($t)  { Write-Host $t }
function Step($t) { Write-Host ''; Write-Host ('== ' + $t) -ForegroundColor Cyan }
function Warn($t) { Write-Host ('AVISO: ' + $t) -ForegroundColor Yellow }
function Die($t)  { Write-Host ('ERROR: ' + $t) -ForegroundColor Red; exit 1 }

function Ask-YesNo([string]$Question, [bool]$Default = $true) {
    $hint = if ($Default) { 'S/n' } else { 's/N' }
    if ($Yes) { Say ("{0} [{1}] -> {2}" -f $Question, $hint, $(if ($Default) { 'S' } else { 'N' })); return $Default }
    while ($true) {
        $a = (Read-Host ("{0} [{1}]" -f $Question, $hint)).Trim().ToLower()
        if ($a -eq '') { return $Default }
        if ($a -in @('s','si','y','yes')) { return $true }
        if ($a -in @('n','no')) { return $false }
    }
}

function Ask-Text([string]$Question, [string]$Default = '') {
    if ($Yes) { return $Default }
    $suffix = if ($Default) { " [$Default]" } else { '' }
    $a = (Read-Host ($Question + $suffix)).Trim().Trim('"')
    if ($a -eq '') { return $Default }
    return $a
}

# Ventanas del Explorador para elegir ficheros y carpetas. El valor por defecto solo indica donde se abre la
# ventana; si se cancela se devuelve '' (con -Yes no se abre nada y se devuelve el valor por defecto).
function New-DialogOwner {
    Add-Type -AssemblyName System.Windows.Forms
    $o = New-Object System.Windows.Forms.Form
    $o.TopMost = $true
    return $o
}
function Pick-File([string]$Title, [string]$Filter, [string]$Default = '') {
    if ($Yes) { return $Default }
    Say "$Title (se abre una ventana para elegirlo)"
    try {
        $owner = New-DialogOwner
        $d = New-Object System.Windows.Forms.OpenFileDialog
        $d.Title = $Title
        $d.Filter = $Filter + '|Todos los archivos|*.*'
        if ($Default -and (Test-Path -LiteralPath $Default -PathType Leaf)) {
            $d.InitialDirectory = Split-Path -Parent $Default
            $d.FileName = Split-Path -Leaf $Default
        }
        $ok = $d.ShowDialog($owner) -eq 'OK'
        $owner.Dispose()
        if ($ok) { return $d.FileName }
        Say '  (cancelado)'
        return ''
    } catch { return Ask-Text $Title $Default }
}
function Pick-Folder([string]$Title, [string]$Default = '') {
    if ($Yes) { return $Default }
    Say "$Title (se abre una ventana para elegirla)"
    try {
        $owner = New-DialogOwner
        $d = New-Object System.Windows.Forms.FolderBrowserDialog
        $d.Description = $Title
        $d.ShowNewFolderButton = $false
        if ($Default -and (Test-Path -LiteralPath $Default -PathType Container)) { $d.SelectedPath = $Default }
        $ok = $d.ShowDialog($owner) -eq 'OK'
        $owner.Dispose()
        if ($ok) { return $d.SelectedPath }
        Say '  (cancelado)'
        return ''
    } catch { return Ask-Text $Title $Default }
}
function Ask-Choice([string]$Question, [string[]]$Valid, [string]$Default) {
    if ($Yes) { Say ("{0} [{1}] -> {1}" -f $Question, $Default); return $Default }
    while ($true) {
        $a = (Read-Host ("{0} [{1}]" -f $Question, $Default)).Trim()
        if ($a -eq '') { return $Default }
        if ($a -in $Valid) { return $a }
        Say ('  Responde ' + ($Valid -join ', '))
    }
}

# Copia de seguridad de un fichero que se va a reemplazar. Devuelve $true si se puede continuar.
function Backup-IfWanted([string]$Path, [string]$Label) {
    if (-not (Test-Path -LiteralPath $Path -PathType Leaf)) { return }
    if (Ask-YesNo ("{0} ya existe y se va a reemplazar. Hacer copia de seguridad?" -f $Label) $true) {
        $bak = $Path + '.bak'
        if (Test-Path -LiteralPath $bak) { $bak = $Path + '.bak.' + $script:Stamp }
        if ($DryRun) { Say "  [dry-run] copia: $bak" } else { Copy-Item -LiteralPath $Path -Destination $bak; Say "  copia: $bak" }
    }
}

function Get-ExeInfo([string]$Path) {
    $fs = [IO.File]::OpenRead($Path)
    try {
        $buf = New-Object byte[] 1024
        [void]$fs.Read($buf, 0, 1024)
        $pe = [BitConverter]::ToInt32($buf, 0x3c)
        $ts = [BitConverter]::ToUInt32($buf, $pe + 8)
        [pscustomobject]@{
            Size  = $fs.Length
            Built = ([datetime]'1970-01-01').AddSeconds($ts)
        }
    } finally { $fs.Close() }
}

# --------------------------------------------------------------- 1. juego ---
Step '1/6  Localizar el juego instalado'
if (-not $GameExe) {
    $found = $null
    foreach ($k in 'HKLM:\SOFTWARE\WOW6432Node\Codemasters\Touring Car', 'HKLM:\SOFTWARE\Codemasters\Touring Car') {
        try {
            $d = (Get-ItemProperty -LiteralPath $k -ErrorAction Stop).GameDirectory
            if ($d -and (Test-Path -LiteralPath (Join-Path $d 'tourcars.exe'))) { $found = Join-Path $d 'tourcars.exe'; break }
        } catch { }
    }
    if ($found) { Say "Detectado: $found" }
    if ($found -and (Ask-YesNo 'Es esta la instalacion que quieres arreglar?' $true)) { $GameExe = $found }
    else { $GameExe = Pick-File 'Selecciona tourcars.exe en la carpeta del juego' 'Juego TOCA (tourcars.exe)|tourcars.exe' $found }
}
if ($GameExe -and (Test-Path -LiteralPath $GameExe -PathType Container)) { $GameExe = Join-Path $GameExe 'tourcars.exe' }
if (-not $GameExe -or -not (Test-Path -LiteralPath $GameExe -PathType Leaf)) {
    Die 'No se encuentra tourcars.exe. El juego no esta instalado: instalalo primero desde el CD y vuelve a ejecutar este script.'
}
$GameExe = (Resolve-Path -LiteralPath $GameExe).ProviderPath
$GameDir = Split-Path -Parent $GameExe
Say "Carpeta del juego: $GameDir"

# Comprobar permiso de escritura (carpetas como Archivos de programa necesitan administrador).
try {
    $probe = Join-Path $GameDir ('.toca_fix_write_test_' + $script:Stamp)
    if (-not $DryRun) { Set-Content -LiteralPath $probe -Value 'x'; Remove-Item -LiteralPath $probe }
} catch {
    Die "No se puede escribir en $GameDir. Ejecuta el instalador como administrador (clic derecho -> Ejecutar como administrador)."
}
if ($DryRun) { Warn 'MODO DRY-RUN: no se modificara nada.' }

# --------------------------------------------------------------- 2. origen ---
Step '2/6  Origen (CD-ROM original o ISO montada)'
function Test-Source([string]$p) {
    $p -and (Test-Path -LiteralPath (Join-Path $p 'DATA') -PathType Container) -and
            (Test-Path -LiteralPath (Join-Path $p 'speech\pc') -PathType Container)
}
if (-not $Source) {
    $cands = @()
    try {
        $cands = @(Get-CimInstance Win32_LogicalDisk -Filter 'DriveType=5' | Where-Object { Test-Source ($_.DeviceID + '\') } |
                   ForEach-Object { $_.DeviceID + '\' })
    } catch { }
    if ($cands.Count -gt 0) { Say ('Unidades con el CD de TOCA: ' + ($cands -join ', ')) }
    $first = $cands | Select-Object -First 1
    if ($first -and (Ask-YesNo "Usar $first como origen?" $true)) { $Source = $first }
    else { $Source = Pick-Folder 'Selecciona la unidad del CD de TOCA o la ISO montada' $first }
}
if (-not (Test-Source $Source)) { Die "El origen '$Source' no parece el CD de TOCA (faltan DATA\ o speech\pc\)." }
$Source = (Resolve-Path -LiteralPath $Source).ProviderPath
Say "Origen: $Source"

# -------------------------------------------------------------- 3. copiar ---
Step '3/6  Copiar lo que falta desde el origen (nunca se sobrescribe nada)'
$avail = @(Get-ChildItem -LiteralPath (Join-Path $Source 'speech\pc') -Directory | ForEach-Object { $_.Name })
$have  = @()
if (Test-Path -LiteralPath (Join-Path $GameDir 'speech\pc')) {
    $have = @(Get-ChildItem -LiteralPath (Join-Path $GameDir 'speech\pc') -Directory | ForEach-Object { $_.Name })
}
Say ('Idiomas de voces en el origen: ' + ($avail -join ', '))
if ($have.Count -gt 0) { Say ('Idiomas ya instalados:          ' + ($have -join ', ')) }

if (-not $Languages) {
    $default = if ($have.Count -gt 0) { ($have -join ',') } else { ($avail -join ',') }
    $ans = Ask-Text 'Idiomas a instalar (separados por coma, o "todos")' $default
    $Languages = if ($ans -eq 'todos' -or $ans -eq 'all') { $avail } else { @($ans -split '[,; ]+' | Where-Object { $_ }) }
} elseif ($Languages.Count -eq 1 -and $Languages[0] -in @('all','todos')) { $Languages = $avail }
$langs = @()
foreach ($l in $Languages) {
    $m = $avail | Where-Object { $_ -ieq $l }
    if ($m) { $langs += $m } else { Warn "El idioma '$l' no existe en el origen; se ignora." }
}

# Lista de lo que debe existir en la carpeta del juego.
$jobs = @()
foreach ($d in 'DATA','fe','help','Video') { $jobs += [pscustomobject]@{ Name = $d; Rel = $d } }
foreach ($l in $langs) { $jobs += [pscustomobject]@{ Name = "speech\pc\$l"; Rel = "speech\pc\$l" } }
$rootFiles = 'mss32.dll','dsetup.dll','3ddriver.txt','tourcars.htm','tourlogo.gif','uninstal.exe'

$copied = 0; $present = 0; $differs = @()
function Sync-File([string]$src, [string]$dst) {
    if (Test-Path -LiteralPath $dst -PathType Leaf) {
        $script:present++
        if ((Get-Item -LiteralPath $src).Length -ne (Get-Item -LiteralPath $dst).Length) { $script:differs += $dst }
        return
    }
    $script:copied++
    if ($DryRun) { return }
    $dir = Split-Path -Parent $dst
    if (-not (Test-Path -LiteralPath $dir)) { New-Item -ItemType Directory -Path $dir | Out-Null }
    Copy-Item -LiteralPath $src -Destination $dst
}
foreach ($j in $jobs) {
    $sdir = Join-Path $Source $j.Rel
    if (-not (Test-Path -LiteralPath $sdir)) { Warn "No existe $($j.Rel) en el origen."; continue }
    $before = $copied
    Get-ChildItem -LiteralPath $sdir -Recurse -File | ForEach-Object {
        $rel = $_.FullName.Substring($Source.Length).TrimStart('\')
        Sync-File $_.FullName (Join-Path $GameDir $rel)
    }
    Say ("  {0,-22} {1} ficheros copiados" -f $j.Name, ($copied - $before))
}
foreach ($f in $rootFiles) {
    $s = Join-Path $Source $f
    if (Test-Path -LiteralPath $s) { Sync-File $s (Join-Path $GameDir $f) }
}
Say ("Copiados: {0}   Ya existian: {1}" -f $copied, $present)
if ($differs.Count -gt 0) {
    Warn ("{0} ficheros ya existentes tienen distinto tamano que en el CD (no se tocan; normal si el parche los actualizo)." -f $differs.Count)
}

# --------------------------------------------------------------- 4. parche ---
Step '4/6  Parche 1.1a'
$info = Get-ExeInfo $GameExe
$isV10 = ($info.Size -eq 788480)
Say ("tourcars.exe actual: {0:N0} bytes, compilado {1:yyyy-MM-dd}" -f $info.Size, $info.Built)
if ($SkipPatch) {
    Say 'Parche omitido (-SkipPatch).'
} else {
    if ($isV10) { Say 'Es la version 1.0 (sin parchear).' }
    else { Say 'No parece la 1.0: probablemente ya esta parcheado.' }
    if (Ask-YesNo 'Aplicar el parche 1.1a ahora?' $isV10) {
        if (-not $PatchExe) { $PatchExe = Pick-File 'Selecciona el parche 1.1a (patchefg.exe / patchsi.exe segun tu CD)' 'Parche 1.1a (*.exe)|*.exe' '' }
        if (-not $PatchExe -or -not (Test-Path -LiteralPath $PatchExe -PathType Leaf)) {
            Warn 'No se indico un parche valido; se omite este paso.'
        } else {
            Backup-IfWanted $GameExe 'tourcars.exe'
            if ($DryRun) { Say "  [dry-run] se ejecutaria: $PatchExe" }
            else {
                Say "Se abrira el parche. Si te pide la carpeta del juego, indica: $GameDir"
                Start-Process -FilePath $PatchExe -WorkingDirectory (Split-Path -Parent $PatchExe) -Wait
                $after = Get-ExeInfo $GameExe
                Say ("tourcars.exe ahora: {0:N0} bytes, compilado {1:yyyy-MM-dd}" -f $after.Size, $after.Built)
                if ($after.Size -eq 788480) { Warn 'El exe sigue siendo la version 1.0: el parche no parece haberse aplicado.' }
                else { Say 'Parche aplicado.' }
            }
        }
    }
}

# ------------------------------------------------------------- 5. DLL + ini ---
Step '5/6  dinput.dll (emulador de puertos VGA), musica y toca_fix.ini'
if (-not $DllPath) {
    foreach ($c in (Join-Path $PSScriptRoot 'dinput.dll'), (Join-Path $PSScriptRoot '..\build\dinput.dll')) {
        if (Test-Path -LiteralPath $c) { $DllPath = $c; break }
    }
    if (-not $DllPath) { $DllPath = Pick-File 'Selecciona dinput.dll (viene en el zip de NeoPatch)' 'dinput.dll|dinput.dll' '' }
}
if (-not $DllPath -or -not (Test-Path -LiteralPath $DllPath -PathType Leaf)) {
    Die "No se encuentra dinput.dll ('$DllPath'). Compilalo con build.sh o usa el publicado."
}
$DllPath = (Resolve-Path -LiteralPath $DllPath).ProviderPath
$dstDll = Join-Path $GameDir 'dinput.dll'
if ((Test-Path -LiteralPath $dstDll) -and ((Get-FileHash $dstDll).Hash -eq (Get-FileHash $DllPath).Hash)) {
    Say 'dinput.dll ya esta instalada y es identica; no se cambia.'
} else {
    Backup-IfWanted $dstDll 'dinput.dll'
    if ($DryRun) { Say "  [dry-run] copiar $DllPath -> $dstDll" } else { Copy-Item -LiteralPath $DllPath -Destination $dstDll -Force; Say 'dinput.dll instalada.' }
}

# Modo sin disco: solo vale si todo esta en la carpeta del juego.
$complete = $true
foreach ($d in 'DATA','fe','Video') { if (-not (Test-Path -LiteralPath (Join-Path $GameDir $d))) { $complete = $false } }
foreach ($l in $langs) { if (-not (Test-Path -LiteralPath (Join-Path $GameDir "speech\pc\$l\FILELEN.DAT"))) { $complete = $false } }
if (-not $complete -and -not $DryRun) { Warn 'Falta contenido en la carpeta del juego (DATA/fe/Video/voces): el modo sin disco no funcionaria.' }

# Valores actuales de toca_fix.ini. Si el fichero existe, una opcion que falte vale 0 (como en la DLL);
# en una instalacion nueva se proponen los valores recomendados.
$ini = Join-Path $GameDir 'toca_fix.ini'
$current = @{}
if (Test-Path -LiteralPath $ini) {
    $inFix = $false
    foreach ($line in Get-Content -LiteralPath $ini) {
        if ($line -match '^\s*\[([^\]]+)\]') { $inFix = $Matches[1].Trim() -eq 'toca-fix' }
        elseif ($inFix -and $line -match '^\s*Xidi\s*=') {
            $current['Xidi'] = if ($line -match '^\s*Xidi\s*=\s*1\s*$') { '1' } else { '0' }
        }
        elseif ($inFix -and $line -match '^\s*(\w+)\s*=\s*(\d+)') { $current[$Matches[1]] = $Matches[2] }
    }
}
$recommended = @{ DisclessMode = '1'; Widescreen = '1'; Race60FPS = '1'; RainTiming = '1'; DrawDistance = '3'; OpponentDetail = '1'; OpponentGrid = '1' }
$iniExists = Test-Path -LiteralPath $ini
function Get-Default([string]$Key) {
    if ($current.ContainsKey($Key)) { return $current[$Key] }
    if ($iniExists) { return '0' }
    return $recommended[$Key]
}

$useDiscless = switch ($Discless) {
    'yes' { $true } 'no' { $false }
    default { Ask-YesNo 'Jugar SIN el CD (solo si tienes el juego original; el juego usara los ficheros de esta carpeta)?' (((Get-Default 'DisclessMode') -eq '1') -and $complete) }
}
# Musica: cinco WAV en NeoPatch\Music, comprobados por cd_extract.exe (longitudes y huellas del CD original).
$musicDir = Join-Path $GameDir 'NeoPatch\Music'
function Test-Music {
    $sizes = @{2=34348652; 3=56262236; 4=53091740; 5=59555036; 6=55457852}
    foreach ($t in 2..6) {
        $f = Join-Path $musicDir ('track{0:D2}.wav' -f $t)
        if (-not (Test-Path -LiteralPath $f -PathType Leaf)) { return $false }
        $n = (Get-Item -LiteralPath $f).Length
        if ($n -ne $sizes[$t] -and -not ($t -eq 6 -and $n -eq 55460204)) { return $false }
    }
    return $true
}
$musicOn = $false
if (Test-Music) {
    Say 'La musica ya esta instalada en NeoPatch\Music.'
    $musicOn = $true
} else {
    $mode = $Music
    if ($mode -eq 'ask') {
        $want = if ($Yes) { $false } else { Ask-YesNo 'Opcional: recuperar la musica original (CD, imagen NRG/CUE o carpeta de WAV)?' $true }
        $mode = if ($want) { '' } else { 'no' }
    }
    if ($mode -ne 'no') {
        if (Test-Path -LiteralPath $musicDir) {
            Warn "$musicDir existe pero no tiene las cinco pistas correctas. Renombrala o borrala y vuelve a ejecutar el instalador."
        } elseif ($DryRun) {
            Say "  [dry-run] extraer la musica en $musicDir"
        } else {
            $extractArgs = @{ Headless = $true; Root = (Join-Path $GameDir 'NeoPatch') }
            if ($mode) { $extractArgs.Mode = $mode }
            if ($MusicSource) { $extractArgs.Source = $MusicSource }
            try {
                & (Join-Path $PSScriptRoot 'Extract-CD.ps1') @extractArgs | Out-Null
                $musicOn = Test-Music
            } catch {
                Warn "No se ha instalado la musica ($($_.Exception.Message)). El juego funciona igual, sin musica."
            }
        }
    }
}

# Mejoras. Las graficas necesitan dgVoodoo2 (ver el README).
Say ''
Say 'Mejoras opcionales (Enter acepta la propuesta; necesitan el exe 1.1a, calidad Alta y dgVoodoo2):'
$opts = [ordered]@{}
$opts.Widescreen     = [int](Ask-YesNo 'Pantalla panoramica 16:9 (necesita dgVoodoo2)?' ((Get-Default 'Widescreen') -eq '1'))
$opts.Race60FPS      = [int](Ask-YesNo 'Carreras a 60 FPS?' ((Get-Default 'Race60FPS') -eq '1'))
$opts.RainTiming     = [int](Ask-YesNo 'Lluvia ajustada al tiempo (recomendado con 60 FPS)?' ((Get-Default 'RainTiming') -eq '1'))
$dd = Get-Default 'DrawDistance'
if ($dd -notin @('0','1','3')) { $dd = '0' }
$opts.DrawDistance   = [int](Ask-Choice 'Distancia de dibujado: 0 = original, 1 = x2,5, 3 = x3' @('0','1','3') $dd)
$opts.OpponentDetail = [int](Ask-YesNo 'Rivales con modelo detallado a mas distancia?' ((Get-Default 'OpponentDetail') -eq '1'))
$opts.OpponentGrid   = [int](Ask-YesNo 'Hasta 16 rivales detallados a la vez (si hay tirones en la salida, responde n)?' ((Get-Default 'OpponentGrid') -eq '1'))

# El mando es independiente de las opciones graficas.
$previousXidi = (Get-Default 'Xidi') -eq '1'
$opts.Xidi = [int]$previousXidi
if ($XidiPath -or (Ask-YesNo 'Activar mando Xbox con vibracion? Necesitas Xidi v5.0.0 Win32' $previousXidi)) {
    if ((Get-FileHash -LiteralPath $GameExe -Algorithm SHA256).Hash -eq '8ce25f70a2cb7b24be7235ffd61ed5e1b2306fb6700cec9c9c4691948b1edfba') {
        . (Join-Path $PSScriptRoot 'Install-Xidi.ps1')
        if (Install-Xidi $XidiPath (Join-Path $PSScriptRoot 'xidi/Xidi.ini') $GameDir) {
            $opts.Xidi = 1
        } else { Warn 'Se conserva el ajuste anterior del mando.' }
    } else { Warn 'El mando requiere tourcars.exe 1.1a reconocido.' }
} else { $opts.Xidi = 0 }

# toca_fix.ini: solo cambian las opciones preguntadas; el resto (Log, comentarios...) se conserva.
# Si no existe, se parte del toca_fix.ini de ejemplo que acompana al instalador.
$lines = [Collections.Generic.List[string]]::new()
$template = Join-Path $PSScriptRoot 'toca_fix.ini'
$base = if (Test-Path -LiteralPath $ini) { $ini } elseif (Test-Path -LiteralPath $template) { $template } else { $null }
if ($base) { foreach ($l in Get-Content -LiteralPath $base) { $lines.Add($l) } }
$start = -1
for ($i = 0; $i -lt $lines.Count; $i++) { if ($lines[$i] -match '^\s*\[toca-fix\]\s*$') { $start = $i; break } }
if ($start -lt 0) { $lines.Add('[toca-fix]'); $start = $lines.Count - 1 }
$end = $lines.Count
for ($i = $start + 1; $i -lt $lines.Count; $i++) { if ($lines[$i] -match '^\s*\[') { $end = $i; break } }
$values = [ordered]@{ DisclessMode = [int]$useDiscless; Music = [int]$musicOn }
foreach ($k in $opts.Keys) { $values[$k] = $opts[$k] }
foreach ($k in $values.Keys) {
    $found = $false
    for ($i = $start + 1; $i -lt $end; $i++) {
        if ($lines[$i] -match ('^\s*' + $k + '\s*=')) { $lines[$i] = "$k=$($values[$k])"; $found = $true }
    }
    if (-not $found) { $lines.Insert($end, "$k=$($values[$k])"); $end++ }
}
$iniText = ($lines -join "`r`n") + "`r`n"
$summary = ($values.Keys | ForEach-Object { "$_=$($values[$_])" }) -join ', '
if ((Test-Path -LiteralPath $ini) -and ((Get-Content -LiteralPath $ini -Raw) -eq $iniText)) {
    Say "toca_fix.ini ya tiene esa configuracion ($summary)."
} else {
    Backup-IfWanted $ini 'toca_fix.ini'
    if ($DryRun) { Say "  [dry-run] escribir $ini ($summary)" }
    else { [IO.File]::WriteAllText($ini, $iniText, [Text.Encoding]::ASCII); Say "toca_fix.ini escrito ($summary)." }
}

# --------------------------------------------------------------- 6. acceso ---
Step '6/6  Acceso directo'
$cd = '.'
if (-not $useDiscless) {
    if (-not $CdDrive) {
        $guess = if ($Source -match '^[A-Za-z]:') { $Source.Substring(0,2) } else { '' }
        $CdDrive = Ask-Text 'Letra de la unidad de CD-ROM que usara el juego (p.ej. G:)' $guess
    }
    if ($CdDrive -notmatch '^[A-Za-z]:?\\?$') { Die "Letra de unidad no valida: '$CdDrive'" }
    $cd = $CdDrive.Substring(0,1).ToUpper() + ':'
}
$LaunchArgs = '"." "' + $cd + '" 0'
$lnkName = 'TOCA Touring Cars.lnk'
function New-Shortcut([string]$Path) {
    if ($DryRun) { Say "  [dry-run] acceso directo: $Path  ($LaunchArgs)"; return }
    $sh = New-Object -ComObject WScript.Shell
    $l = $sh.CreateShortcut($Path)
    $l.TargetPath = $GameExe
    $l.Arguments = $LaunchArgs
    $l.WorkingDirectory = $GameDir
    $l.IconLocation = "$GameExe,0"
    $l.Description = 'TOCA Touring Car Championship'
    $l.Save()
    Say "Acceso directo: $Path"
}
$lnk = Join-Path $GameDir $lnkName
if (Test-Path -LiteralPath $lnk) { Backup-IfWanted $lnk $lnkName }
New-Shortcut $lnk
$wantDesk = switch ($DesktopShortcut) { 'yes' { $true } 'no' { $false } default { Ask-YesNo 'Crear tambien un acceso directo en el escritorio?' $false } }
if ($wantDesk) {
    $dl = Join-Path ([Environment]::GetFolderPath('Desktop')) $lnkName
    if (Test-Path -LiteralPath $dl) { Backup-IfWanted $dl $lnkName }
    New-Shortcut $dl
}

Step 'Listo'
Say "Juego: $GameDir"
Say "Lanza el juego con el acceso directo '$lnkName'."
Say ''
Write-Host 'IMPORTANTE: todo esto solo funciona bien combinado con dgVoodoo2.' -ForegroundColor Yellow
Write-Host '  Descargalo de https://github.com/dege-diosg/dgVoodoo2 y copia DDraw.dll, D3DImm.dll y dgVoodoo.conf' -ForegroundColor Yellow
Write-Host '  junto a tourcars.exe. La pantalla 16:9 lo necesita, y los videos necesitan SystemHookFlags = gdi' -ForegroundColor Yellow
Write-Host '  en [GeneralExt] de dgVoodoo.conf (hay un ejemplo en el README del proyecto).' -ForegroundColor Yellow
