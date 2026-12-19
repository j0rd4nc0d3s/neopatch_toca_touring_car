# Private 4B prototype. Only the verified mixed-mode NER5 pressing is supported.
param([Parameter(Mandatory)][string]$Image, [Parameter(Mandatory)][string]$GameDir)
$ErrorActionPreference = 'Stop'
$expected = 'f600ce955c4acd890da0a4dcd43a78e576862c612c6e5380dbd9440a82467133'
$dest = Join-Path (Join-Path $GameDir 'NeoPatch') 'Music'
$src = [IO.File]::Open($Image,'Open','Read','Read')
function BigEndian([int]$count) {
    [long]$v = 0
    for ($i=0;$i -lt $count;$i++) {
        $b = $src.ReadByte()
        if ($b -lt 0) { throw 'NRG incompleto' }
        $v = ($v -shl 8) -bor $b
    }
    return $v
}
function Require-Tag([string]$tag) {
    foreach ($b in [Text.Encoding]::ASCII.GetBytes($tag)) {
        if ($src.ReadByte() -ne $b) { throw "Falta $tag" }
    }
}
function Write-Track($path, [int]$size) {
    $out = [IO.BinaryWriter]::new([IO.File]::Open($path,'CreateNew','Write'))
    try {
        $out.Write([Text.Encoding]::ASCII.GetBytes('RIFF'))
        $out.Write([int]($size+36))
        $out.Write([Text.Encoding]::ASCII.GetBytes('WAVEfmt '))
        $out.Write([int]16)
        $out.Write([int16]1)
        $out.Write([int16]2)
        $out.Write([int]44100)
        $out.Write([int]176400)
        $out.Write([int16]4)
        $out.Write([int16]16)
        $out.Write([Text.Encoding]::ASCII.GetBytes('data'))
        $out.Write($size)
        $buf = New-Object byte[] 1048576
        while ($size -gt 0) {
            $n = $src.Read($buf,0,[Math]::Min($buf.Length,$size))
            if (!$n) { throw 'Lectura incompleta' }
            $out.Write($buf,0,$n)
            $size -= $n
        }
    } finally { $out.Dispose() }
}
$stage = $null
try {
    if ($src.Length -ne 627720830 -or (Get-FileHash -InputStream $src -Algorithm SHA256).Hash -ne $expected) {
        throw 'Imagen distinta de la NRG verificada. No se ha extraido nada.'
    }
    $src.Position = $src.Length - 12
    Require-Tag 'NER5'
    $end = BigEndian 8
    $src.Position = $end
    Require-Tag 'CUEX'
    if ((BigEndian 4) -ne 112) { throw 'CUEX' }
    $lba = @()
    for ($i=0;$i -lt 14;$i++) {
        $entry = BigEndian 4
        $pos = BigEndian 4
        if (($entry -band 65535) -eq 256) { $lba += $pos }
    }
    Require-Tag 'DAOX'
    if ((BigEndian 4) -ne 274 -or $lba.Count -ne 7) { throw 'DAOX' }
    $src.Position += 22 + 42
    $tracks = @()
    for ($i=1;$i -le 5;$i++) {
        $src.Position += 12
        if ((BigEndian 2) -ne 2352 -or (BigEndian 1) -ne 7) { throw 'No es CD-DA' }
        $src.Position += 11
        $start = BigEndian 8
        $stop = BigEndian 8
        if ($start -lt 0 -or $stop -gt $end -or $stop -le $start -or
            ($i -gt 1 -and $start -ne $previous) -or
            ($stop-$start) -ne 2352*($lba[$i+1]-$lba[$i])) { throw 'Indices incompatibles' }
        $previous = $stop
        $tracks += [pscustomobject]@{Name=('track{0:D2}.wav' -f ($i+1)); Offset=$start; Size=$stop-$start; LBA=$lba[$i]}
    }
    if (Test-Path -LiteralPath $dest) {
        $cache = Get-Content -LiteralPath (Join-Path $dest 'manifest.json') -Raw | ConvertFrom-Json
        if ($cache.version -ne 1 -or $cache.image -ne $expected -or $cache.tracks.Count -ne 5) { throw 'Destino ocupado' }
        foreach ($t in $tracks) {
            $saved = @($cache.tracks | Where-Object { $_.Name -eq $t.Name })
            if ($saved.Count -ne 1 -or $saved[0].LBA -ne $t.LBA -or
                $saved[0].Offset -ne $t.Offset -or $saved[0].Size -ne $t.Size -or
                $saved[0].Hash -ne (Get-FileHash -LiteralPath (Join-Path $dest $t.Name) -Algorithm SHA256).Hash) {
                throw 'Copia modificada. Se conserva sin sobrescribir.'
            }
        }
        Write-Host 'Cinco pistas ya verificadas.'
        return
    }
    $tmp = "$dest-$([guid]::NewGuid())"
    [IO.Directory]::CreateDirectory($tmp) | Out-Null
    $stage = $tmp
    foreach ($t in $tracks) {
        $src.Position = $t.Offset
        $path = Join-Path $stage $t.Name
        Write-Track $path $t.Size
        $t | Add-Member -NotePropertyName Hash -NotePropertyValue (Get-FileHash -LiteralPath $path -Algorithm SHA256).Hash
    }
    @{version=1;image=$expected;tracks=$tracks} | ConvertTo-Json -Depth 4 |
        Set-Content -LiteralPath (Join-Path $stage 'manifest.json') -Encoding ASCII
    [IO.Directory]::Move($stage,$dest)
    $stage = $null
} finally {
    $src.Dispose()
    if ($stage) { [IO.Directory]::Delete($stage,$true) }
}
