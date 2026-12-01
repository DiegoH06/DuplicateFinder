param([Parameter(Mandatory=$true)][string]$ExePath)
$ErrorActionPreference = 'Stop'
$exe = (Resolve-Path $ExePath).Path
$passed = 0
$skipped = 0
function Assert($condition, $message) { if (-not $condition) { throw $message } }
function ScanJson([string]$path, [string[]]$options = @()) {
    $output = & $script:exe scan $path @options --json | Out-String
    $code = $LASTEXITCODE
    return @{ Data = ($output | ConvertFrom-Json); Code = $code }
}
function New-TempRoot {
    $path = Join-Path ([IO.Path]::GetTempPath()) ("DuplicateFinder tests " + [guid]::NewGuid().ToString('N'))
    [IO.Directory]::CreateDirectory($path) | Out-Null
    return $path
}
try {
    # Todas las fixtures se crean bajo TEMP y se eliminan al terminar cada caso.
    Assert ((& $exe version) -match '1\.0\.0') 'version command failed'
    Assert ((& $exe help) -match 'Uso:') 'help command failed'
    $passed++

    # Distingue igualdad de contenido de igualdad de nombres y comprueba rutas con espacios.
    $root = New-TempRoot
    try {
        [IO.File]::WriteAllBytes((Join-Path $root 'one.txt'), [Text.Encoding]::UTF8.GetBytes('same data'))
        [IO.File]::WriteAllBytes((Join-Path $root 'different name.bin'), [Text.Encoding]::UTF8.GetBytes('same data'))
        $r = ScanJson $root @('--recursive')
        Assert ($r.Code -eq 0 -and $r.Data.files_discovered -eq 2 -and $r.Data.duplicate_groups -eq 1 -and $r.Data.recoverable_bytes -eq 9) 'duplicate detection or spaced paths failed'
        $passed++
    } finally { Remove-Item -LiteralPath $root -Recurse -Force }

    # Agrupa los casos de nombre igual, tamaño distinto, carpeta vacía y recursión.
    $root = New-TempRoot
    try {
        [IO.Directory]::CreateDirectory((Join-Path $root 'a')) | Out-Null
        [IO.Directory]::CreateDirectory((Join-Path $root 'b')) | Out-Null
        [IO.File]::WriteAllText((Join-Path $root 'a\report.txt'), 'alpha')
        [IO.File]::WriteAllText((Join-Path $root 'b\report.txt'), 'bravo')
        [IO.File]::WriteAllText((Join-Path $root 'larger.bin'), 'much larger')
        $r = ScanJson $root @()
        Assert ($r.Data.files_discovered -eq 3 -and $r.Data.duplicate_groups -eq 0) 'same-name different-content or size handling failed'
        Remove-Item -LiteralPath (Join-Path $root 'a\report.txt')
        Remove-Item -LiteralPath (Join-Path $root 'b\report.txt')
        Remove-Item -LiteralPath (Join-Path $root 'larger.bin')
        $r = ScanJson $root @()
        Assert ($r.Data.files_discovered -eq 0) 'empty directory scan failed'
        [IO.File]::WriteAllText((Join-Path $root 'a\nested.txt'), 'nested')
        $shallow = ScanJson $root @('--no-recursive')
        $deep = ScanJson $root @('--recursive')
        Assert ($shallow.Data.files_discovered -eq 0 -and $deep.Data.files_discovered -eq 1) 'recursive traversal options failed'
        $passed++
    } finally { Remove-Item -LiteralPath $root -Recurse -Force }

    # Dos archivos de 16 MiB verifican hashing por bloques y el cálculo de bytes recuperables.
    $root = New-TempRoot
    try {
        $bytes = New-Object byte[] (1024 * 1024)
        for ($i = 0; $i -lt $bytes.Length; $i++) { $bytes[$i] = [byte]($i % 251) }
        foreach ($name in @('large-a', 'large-b')) {
            $stream = [IO.File]::Open((Join-Path $root $name), [IO.FileMode]::CreateNew)
            try { for ($i = 0; $i -lt 16; $i++) { $stream.Write($bytes, 0, $bytes.Length) } } finally { $stream.Dispose() }
        }
        $r = ScanJson $root @()
        Assert ($r.Data.duplicate_groups -eq 1 -and $r.Data.recoverable_bytes -eq 16MB) 'large-file streaming/hash test failed'
        $passed++
    } finally { Remove-Item -LiteralPath $root -Recurse -Force }

    # ACL depende del contexto de ejecución; si Windows no la aplica, el caso se marca omitido.
    $root = New-TempRoot
    try {
        $denied = Join-Path $root 'inaccessible.txt'
        [IO.File]::WriteAllText($denied, 'secret')
        [IO.File]::WriteAllText((Join-Path $root 'readable.txt'), 'secret')
        $identity = [Security.Principal.WindowsIdentity]::GetCurrent().Name
        & icacls.exe $denied /deny "$($identity):(R)" | Out-Null
        $aclApplied = $LASTEXITCODE -eq 0
        $canRead = $true
        try { $probe = [IO.File]::OpenRead($denied); $probe.Dispose() } catch { $canRead = $false }
        if (-not $aclApplied -or $canRead) {
            Write-Host 'SKIP: el entorno no aplica ACL de acceso denegado al usuario actual'
            $skipped++
        } else {
            $r = ScanJson $root @()
            Assert ($r.Data.errors.Count -gt 0) 'inaccessible file did not report an error'
            $passed++
            & icacls.exe $denied /remove:d $identity /C | Out-Null
        }
    } finally {
        & icacls.exe $root /reset /T /C 2>$null | Out-Null
        Remove-Item -LiteralPath $root -Recurse -Force -ErrorAction SilentlyContinue
    }

    Write-Host "Pruebas completadas: $passed aprobadas; $skipped omitidas."
} catch {
    Write-Error $_
    exit 1
}
