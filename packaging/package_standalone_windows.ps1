<#
.SYNOPSIS
Creates a single-file Windows package for an installed PowerCommTools Release app.

.DESCRIPTION
Stages the selected executable, deploys its Qt/QML runtime, recursively closes
DLL dependencies, and emits a 7-Zip self-extracting executable under dist.
Supported applications: PowerCommTools, PowerComm104, PowerComm61850,
PowerCommModbus.

.EXAMPLE
powershell -ExecutionPolicy Bypass -File packaging/package_standalone_windows.ps1

.EXAMPLE
powershell -ExecutionPolicy Bypass -File packaging/package_standalone_windows.ps1 -App PowerComm104

.EXAMPLE
powershell -ExecutionPolicy Bypass -File packaging/package_standalone_windows.ps1 -App PowerCommTools -Build
#>
[CmdletBinding()]
param(
    [ValidateSet('PowerCommTools', 'PowerComm104', 'PowerComm61850', 'PowerCommModbus')]
    [string]$App = 'PowerCommTools',
    [switch]$Build,
    [string]$InstallDir = "",
    [string]$OutDir = "",
    [string]$QtBin = "",
    [string]$SevenZip = "",
    [string]$SfxModule = "",
    [string]$Dumpbin = "",
    [string]$Version = "",
    [string]$RepoRoot = ""
)

$ErrorActionPreference = 'Stop'

function Write-PctStep {
    param([string]$Message)
    Write-Host "== $Message" -ForegroundColor Cyan
}

function Invoke-PctNativeCommand {
    param(
        [string]$FilePath,
        [string[]]$ArgumentList,
        [switch]$Quiet
    )

    # Windows PowerShell ISE promotes any native stderr text to an ErrorRecord.
    # Capture it with Continue and use the process exit code as the authority;
    # tools such as windeployqt legitimately write warnings to stderr on success.
    $previousErrorActionPreference = $ErrorActionPreference
    $nativeOutput = @()
    $nativeExitCode = -1
    try {
        $ErrorActionPreference = 'Continue'
        $nativeOutput = @(& $FilePath @ArgumentList 2>&1)
        $nativeExitCode = $LASTEXITCODE
    } finally {
        $ErrorActionPreference = $previousErrorActionPreference
    }

    $outputText = @($nativeOutput | ForEach-Object { "$_" })
    if (-not $Quiet) {
        foreach ($line in $outputText) { Write-Host $line }
    }
    [PSCustomObject]@{
        ExitCode = $nativeExitCode
        Output = $outputText
    }
}

function Remove-PctTemporaryDirectory {
    param([string]$Path)
    if (-not $Path -or -not (Test-Path -LiteralPath $Path)) { return }

    $resolvedPath = [IO.Path]::GetFullPath($Path).TrimEnd([IO.Path]::DirectorySeparatorChar)
    $temporaryRoot = [IO.Path]::GetFullPath([IO.Path]::GetTempPath()).TrimEnd([IO.Path]::DirectorySeparatorChar)
    $temporaryPrefix = $temporaryRoot + [IO.Path]::DirectorySeparatorChar
    if (-not $resolvedPath.StartsWith($temporaryPrefix, [StringComparison]::OrdinalIgnoreCase)) {
        throw "Refusing to delete a path outside the temporary directory: $resolvedPath"
    }
    Remove-Item -LiteralPath $resolvedPath -Recurse -Force
}

function Find-PctQtBin {
    param([string]$Path, [string]$Root)

    $candidates = New-Object System.Collections.Generic.List[string]
    if ($Path) { $candidates.Add($Path) }

    $cachePath = Join-Path $Root '.build\windows-msvc-release\CMakeCache.txt'
    if (Test-Path -LiteralPath $cachePath) {
        $qtDirectoryLine = Get-Content -LiteralPath $cachePath |
            Where-Object { $_ -match '^Qt6_DIR:PATH=(.+)$' } |
            Select-Object -First 1
        if ($qtDirectoryLine -and $qtDirectoryLine -match '^Qt6_DIR:PATH=(.+)$') {
            $qtCmakeDirectory = $Matches[1]
            $candidates.Add([IO.Path]::GetFullPath((Join-Path $qtCmakeDirectory '..\..\..\bin')))
        }
    }

    $candidates.Add('C:\Qt\6.10.3\msvc2022_64\bin')
    foreach ($candidate in $candidates) {
        if (Test-Path -LiteralPath (Join-Path $candidate 'windeployqt.exe') -PathType Leaf) {
            return [IO.Path]::GetFullPath($candidate)
        }
        if (Test-Path -LiteralPath (Join-Path $candidate 'windeployqt6.exe') -PathType Leaf) {
            return [IO.Path]::GetFullPath($candidate)
        }
    }
    throw 'Qt 6 windeployqt was not found. Pass the Qt bin directory with -QtBin.'
}

function Find-PctDumpbin {
    param([string]$Path)

    if ($Path) {
        if (-not (Test-Path -LiteralPath $Path -PathType Leaf)) {
            throw "dumpbin.exe was not found: $Path"
        }
        return [IO.Path]::GetFullPath($Path)
    }

    $command = Get-Command dumpbin.exe -ErrorAction SilentlyContinue
    if ($command) { return $command.Source }

    $vswhere = Join-Path ${env:ProgramFiles(x86)} 'Microsoft Visual Studio\Installer\vswhere.exe'
    if (Test-Path -LiteralPath $vswhere) {
        $installation = & $vswhere -latest -products '*' `
            -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 `
            -property installationPath
        if ($LASTEXITCODE -eq 0 -and $installation) {
            $toolsRoot = Join-Path $installation 'VC\Tools\MSVC'
            $toolVersions = Get-ChildItem -LiteralPath $toolsRoot -Directory |
                Sort-Object { [version]$_.Name } -Descending
            foreach ($toolVersion in $toolVersions) {
                $candidate = Join-Path $toolVersion.FullName 'bin\Hostx64\x64\dumpbin.exe'
                if (Test-Path -LiteralPath $candidate -PathType Leaf) { return $candidate }
            }
        }
    }
    throw 'dumpbin.exe was not found. Install MSVC C++ tools or pass -Dumpbin.'
}

function Find-PctSevenZip {
    param([string]$Path)

    $candidates = @(
        $Path,
        (Join-Path $env:ProgramFiles '7-Zip\7z.exe'),
        (Join-Path ${env:ProgramFiles(x86)} '7-Zip\7z.exe')
    ) | Where-Object { $_ }
    foreach ($candidate in $candidates) {
        if (Test-Path -LiteralPath $candidate -PathType Leaf) {
            return [IO.Path]::GetFullPath($candidate)
        }
    }
    throw '7z.exe was not found. Install 7-Zip or pass -SevenZip.'
}

function Find-PctSfxModule {
    param([string]$Path, [string]$Root)

    $candidates = New-Object System.Collections.Generic.List[string]
    if ($Path) { $candidates.Add($Path) }
    $candidates.Add((Join-Path $Root 'packaging\tools\7zSD.sfx'))
    # Keep the reference repository usable as a development-time fallback.
    $candidates.Add((Join-Path $Root '..\pointmatchguide\packaging\tools\7zSD.sfx'))
    $candidates.Add((Join-Path $env:ProgramFiles '7-Zip\7zSD.sfx'))
    $candidates.Add((Join-Path ${env:ProgramFiles(x86)} '7-Zip\7zSD.sfx'))

    foreach ($candidate in $candidates) {
        if (Test-Path -LiteralPath $candidate -PathType Leaf) {
            return [IO.Path]::GetFullPath($candidate)
        }
    }
    throw '7zSD.sfx was not found. Obtain it from the 7-Zip LZMA SDK and pass -SfxModule.'
}

function Get-PctDllImports {
    param([string]$Binary, [string]$DumpbinPath)

    $result = Invoke-PctNativeCommand -FilePath $DumpbinPath `
        -ArgumentList @('/nologo', '/dependents', $Binary) -Quiet
    if ($result.ExitCode -ne 0) {
        throw "Could not inspect runtime dependencies for ${Binary}:`n$($result.Output -join "`n")"
    }
    foreach ($line in $result.Output) {
        if ("$line" -match '^\s*([^\s\\/:]+\.dll)\s*$') { $Matches[1] }
    }
}

function Copy-PctRuntimeDependencies {
    param(
        [string[]]$EntryFiles,
        [string]$Destination,
        [string[]]$SearchDirectories,
        [string]$DumpbinPath,
        [string]$SystemDirectory = (Join-Path $env:WINDIR 'System32')
    )

    $pending = New-Object 'System.Collections.Generic.Queue[string]'
    $visited = New-Object 'System.Collections.Generic.HashSet[string]' ([StringComparer]::OrdinalIgnoreCase)
    foreach ($entry in $EntryFiles) { $pending.Enqueue($entry) }

    while ($pending.Count -gt 0) {
        $binary = $pending.Dequeue()
        $binaryPath = [IO.Path]::GetFullPath($binary)
        if (-not $visited.Add($binaryPath)) { continue }

        foreach ($name in @(Get-PctDllImports -Binary $binaryPath -DumpbinPath $DumpbinPath)) {
            if ($name -match '^(api-ms-|ext-ms-)') { continue }

            $source = $null
            $candidateDirectories = @($Destination, (Split-Path -Parent $binaryPath)) + $SearchDirectories
            foreach ($directory in $candidateDirectories) {
                if (-not $directory) { continue }
                $candidate = Join-Path $directory $name
                if (Test-Path -LiteralPath $candidate -PathType Leaf) {
                    $source = $candidate
                    break
                }
            }

            if (-not $source) {
                $systemFile = Join-Path $SystemDirectory $name
                if (Test-Path -LiteralPath $systemFile -PathType Leaf) {
                    if ($name -match '^(vcruntime140[^.]*|msvcp140[^.]*|concrt140)\.dll$') {
                        $source = $systemFile
                    } else {
                        continue
                    }
                }
            }

            if (-not $source) {
                throw "Missing runtime dependency '$name' required by '$binaryPath'."
            }

            $target = Join-Path $Destination $name
            if ([IO.Path]::GetFullPath($source) -ne [IO.Path]::GetFullPath($target)) {
                Copy-Item -LiteralPath $source -Destination $target -Force
            }
            $pending.Enqueue($target)
        }
    }
}

function Join-PctFiles {
    param([string[]]$InputFiles, [string]$OutputFile)

    $outputStream = [IO.File]::Create($OutputFile)
    try {
        foreach ($inputFile in $InputFiles) {
            $inputStream = [IO.File]::OpenRead($inputFile)
            try { $inputStream.CopyTo($outputStream) } finally { $inputStream.Dispose() }
        }
    } finally {
        $outputStream.Dispose()
    }
}

if (-not $RepoRoot) { $RepoRoot = Split-Path -Parent $PSScriptRoot }
$RepoRoot = [IO.Path]::GetFullPath($RepoRoot)
if (-not $InstallDir) { $InstallDir = Join-Path $RepoRoot 'install\windows-msvc-release' }
if (-not $OutDir) { $OutDir = Join-Path $RepoRoot 'dist' }
$InstallDir = [IO.Path]::GetFullPath($InstallDir)
$OutDir = [IO.Path]::GetFullPath($OutDir)

if ($Build) {
    Write-PctStep 'Configure, build and install Windows Release'
    $cmake = (Get-Command cmake.exe -ErrorAction Stop).Source
    Push-Location $RepoRoot
    try {
        $configureResult = Invoke-PctNativeCommand -FilePath $cmake `
            -ArgumentList @('--preset', 'windows-msvc-release')
        if ($configureResult.ExitCode -ne 0) { throw 'CMake configure failed.' }
        $buildResult = Invoke-PctNativeCommand -FilePath $cmake `
            -ArgumentList @('--build', '--preset', 'windows-msvc-release')
        if ($buildResult.ExitCode -ne 0) { throw 'CMake Release build failed.' }
        $installResult = Invoke-PctNativeCommand -FilePath $cmake `
            -ArgumentList @('--install', '.build\windows-msvc-release', '--config',
                'Release', '--prefix', $InstallDir)
        if ($installResult.ExitCode -ne 0) { throw 'CMake Release install failed.' }
    } finally {
        Pop-Location
    }
}

$application = Join-Path $InstallDir "bin\$App.exe"
if (-not (Test-Path -LiteralPath $application -PathType Leaf)) {
    throw "Installed Release application not found: $application. Run cmake --install first or pass -Build."
}

if (-not $Version) {
    $rootCmake = Get-Content -LiteralPath (Join-Path $RepoRoot 'CMakeLists.txt') -Raw
    if ($rootCmake -match 'project\s*\(\s*PowerCommTools\s+VERSION\s+([0-9]+(?:\.[0-9]+)+)') {
        $Version = $Matches[1]
    } else {
        throw 'Could not read the release version from CMakeLists.txt. Pass -Version explicitly.'
    }
}

$QtBin = Find-PctQtBin -Path $QtBin -Root $RepoRoot
$Dumpbin = Find-PctDumpbin -Path $Dumpbin
$SevenZip = Find-PctSevenZip -Path $SevenZip
$SfxModule = Find-PctSfxModule -Path $SfxModule -Root $RepoRoot
$deployTool = Join-Path $QtBin 'windeployqt6.exe'
if (-not (Test-Path -LiteralPath $deployTool -PathType Leaf)) {
    $deployTool = Join-Path $QtBin 'windeployqt.exe'
}

$stagingPrefix = $App.ToLowerInvariant()
Write-Host "   Application : $application"
Write-Host "   Qt bin      : $QtBin"
Write-Host "   SFX module  : $SfxModule"

$temporaryId = [Guid]::NewGuid().ToString('N')
$packageRoot = Join-Path ([IO.Path]::GetTempPath()) "${stagingPrefix}_pkg_$temporaryId"
$workRoot = Join-Path ([IO.Path]::GetTempPath()) "${stagingPrefix}_sfx_$temporaryId"

try {
    Write-PctStep "Stage the $App runtime"
    New-Item -ItemType Directory -Path $packageRoot -Force | Out-Null
    New-Item -ItemType Directory -Path $workRoot -Force | Out-Null
    $stagedApplication = Join-Path $packageRoot "$App.exe"
    Copy-Item -LiteralPath $application -Destination $stagedApplication

    # Qt loads the DirectX shader compiler pair dynamically, so it does not
    # appear in PE import tables. Seed it from the CMake install tree before
    # windeployqt probes the staged application.
    foreach ($runtimeHelper in @('dxcompiler.dll', 'dxil.dll')) {
        $installedHelper = Join-Path (Join-Path $InstallDir 'bin') $runtimeHelper
        if (Test-Path -LiteralPath $installedHelper -PathType Leaf) {
            Copy-Item -LiteralPath $installedHelper -Destination $packageRoot -Force
        }
    }

    Write-PctStep 'Deploy Qt, QML and plugin runtimes'
    $deployResult = Invoke-PctNativeCommand -FilePath $deployTool `
        -ArgumentList @('--release', '--no-compiler-runtime', '--verbose', '0',
            '--qmldir', (Join-Path $RepoRoot 'src'), $stagedApplication) -Quiet
    if ($deployResult.ExitCode -ne 0) {
        throw "windeployqt failed:`n$($deployResult.Output -join "`n")"
    }

    Write-PctStep 'Collect and validate the recursive DLL dependency closure'
    $runtimeEntries = @($stagedApplication) + @(
        Get-ChildItem -LiteralPath $packageRoot -Filter '*.dll' -Recurse -File |
            ForEach-Object { $_.FullName }
    )
    Copy-PctRuntimeDependencies -EntryFiles $runtimeEntries -Destination $packageRoot `
        -SearchDirectories @((Join-Path $InstallDir 'bin'), $QtBin) -DumpbinPath $Dumpbin

    # Dependencies copied during traversal must also be treated as entries. A second
    # pass is cheap and guarantees that the final staged directory is closed.
    $finalEntries = @($stagedApplication) + @(
        Get-ChildItem -LiteralPath $packageRoot -Filter '*.dll' -Recurse -File |
            ForEach-Object { $_.FullName }
    )
    Copy-PctRuntimeDependencies -EntryFiles $finalEntries -Destination $packageRoot `
        -SearchDirectories @((Join-Path $InstallDir 'bin'), $QtBin) -DumpbinPath $Dumpbin

    Write-PctStep 'Create the 7-Zip single-file self-extractor'
    $archivePath = Join-Path $workRoot "$stagingPrefix.7z"
    Push-Location $packageRoot
    try {
        $archiveResult = Invoke-PctNativeCommand -FilePath $SevenZip `
            -ArgumentList @('a', '-t7z', '-mx9', $archivePath, '*') -Quiet
        if ($archiveResult.ExitCode -ne 0) {
            throw "7-Zip compression failed:`n$($archiveResult.Output -join "`n")"
        }
    } finally {
        Pop-Location
    }

    $configPath = Join-Path $workRoot 'sfxconfig.txt'
    $configLines = @(
        ';!@Install@!UTF-8!',
        "Title=`"$App $Version`"",
        'Progress="no"',
        "RunProgram=`"$App.exe`"",
        ';!@InstallEnd@!'
    )
    $configText = ($configLines -join "`r`n") + "`r`n"
    [IO.File]::WriteAllText($configPath, $configText, (New-Object Text.UTF8Encoding($false)))

    New-Item -ItemType Directory -Path $OutDir -Force | Out-Null
    $standaloneExecutable = Join-Path $OutDir "${App}_${Version}_standalone.exe"
    if (Test-Path -LiteralPath $standaloneExecutable) {
        Remove-Item -LiteralPath $standaloneExecutable -Force
    }
    Join-PctFiles -InputFiles @($SfxModule, $configPath, $archivePath) `
        -OutputFile $standaloneExecutable

    Write-PctStep 'Verify the single-file archive'
    $verifyResult = Invoke-PctNativeCommand -FilePath $SevenZip `
        -ArgumentList @('t', $standaloneExecutable) -Quiet
    if ($verifyResult.ExitCode -ne 0) {
        Remove-Item -LiteralPath $standaloneExecutable -Force
        throw "The generated single-file archive failed verification:`n$($verifyResult.Output -join "`n")"
    }

    $outputSize = (Get-Item -LiteralPath $standaloneExecutable).Length
    Write-Host ''
    Write-Host "$App single-file package created:" -ForegroundColor Green
    Write-Host "  $standaloneExecutable"
    Write-Host ('  Size: {0:N1} MiB' -f ($outputSize / 1MB))
} finally {
    Remove-PctTemporaryDirectory -Path $workRoot
    Remove-PctTemporaryDirectory -Path $packageRoot
}
