param(
    [Parameter(Mandatory = $true)][string]$HelperPath,
    [Parameter(Mandatory = $true)][string]$TestDir
)

$ErrorActionPreference = 'Stop'
$powerShell = (Get-Process -Id $PID).Path
$installDir = [IO.Path]::GetFullPath((Join-Path $TestDir 'default install'))
$appPath = Join-Path $installDir 'bin\PowerComm104.exe'
$unrelatedPath = Join-Path $installDir 'bin\Unrelated.exe'
$decoderPath = Join-Path $installDir 'libexec\libredwg\dwg2dxf.exe'
$stderrPath = Join-Path $TestDir 'stderr.txt'

foreach ($path in @($appPath, $unrelatedPath, $decoderPath)) {
    [IO.Directory]::CreateDirectory([IO.Path]::GetDirectoryName($path)) | Out-Null
    [IO.File]::WriteAllText($path, 'fixture')
}

function Invoke-PrefixSelection {
    param([string]$Configuration = 'Release', [switch]$AllowAlternate)

    $arguments = @('-NoProfile', '-NonInteractive', '-ExecutionPolicy', 'Bypass',
        '-File', $HelperPath, '-InstallDir', $installDir, '-Configuration', $Configuration,
        '-Applications', 'PowerCommTools PowerComm104')
    if ($AllowAlternate) { $arguments += '-AllowAlternate' }

    # Windows PowerShell wraps native stderr in error records even when redirected.
    $ErrorActionPreference = 'Continue'
    $output = & $powerShell @arguments 2> $stderrPath
    $exitCode = $LASTEXITCODE
    return [PSCustomObject]@{
        Prefix = ($output -join "`n").Trim()
        Diagnostic = Get-Content -LiteralPath $stderrPath -Raw
        ExitCode = $exitCode
    }
}

function Assert-AlternatePrefix($result, [string]$configuration, [string]$lockedFileName) {
    if ($result.ExitCode -ne 0 -or [string]::IsNullOrEmpty($result.Prefix)) {
        throw "Expected an alternate prefix for $lockedFileName. $($result.Diagnostic)"
    }
    $parent = [IO.Path]::GetDirectoryName($result.Prefix)
    $leaf = [IO.Path]::GetFileName($result.Prefix)
    if ($parent -ne $installDir -or $leaf -notlike "windows-local-$configuration-*") {
        throw "Unexpected alternate prefix $($result.Prefix)"
    }
    if ($result.Diagnostic -notmatch [regex]::Escape($lockedFileName)) {
        throw "Expected the alternate installation diagnostic to name $lockedFileName. $($result.Diagnostic)"
    }
}

# Lock the file in this process while a fresh PowerShell process probes the installation.
$lock = [IO.File]::Open($unrelatedPath, 'Open', 'Read', 'None')
try {
    $normal = Invoke-PrefixSelection -AllowAlternate
    if ($normal.ExitCode -ne 0 -or $normal.Prefix -ne $installDir) {
        throw "Expected the normal prefix when only an unrelated file is locked. $($normal.Diagnostic)"
    }
} finally { $lock.Dispose() }

$lock = [IO.File]::Open($appPath, 'Open', 'Read', 'None')
try {
    $alternate = Invoke-PrefixSelection -AllowAlternate
    Assert-AlternatePrefix $alternate 'release' 'PowerComm104.exe'
    $nextAlternate = Invoke-PrefixSelection -AllowAlternate
    Assert-AlternatePrefix $nextAlternate 'release' 'PowerComm104.exe'
    if ($alternate.Prefix -eq $nextAlternate.Prefix) { throw 'Expected unique alternate installation paths' }

    $explicit = Invoke-PrefixSelection
    if ($explicit.ExitCode -eq 0 -or $explicit.Prefix -or $explicit.Diagnostic -notmatch 'PowerComm104\.exe') {
        throw "An explicit installation must fail when PowerComm104.exe is locked. $($explicit.Diagnostic)"
    }
} finally { $lock.Dispose() }

$lock = [IO.File]::Open($decoderPath, 'Open', 'Read', 'None')
try {
    $alternate = Invoke-PrefixSelection -Configuration Debug -AllowAlternate
    Assert-AlternatePrefix $alternate 'debug' 'dwg2dxf.exe'
} finally { $lock.Dispose() }
