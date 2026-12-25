<#
.SYNOPSIS
Creates a single-file Windows package for an installed PowerCommTools Release app.

.DESCRIPTION
Stages the selected executable, deploys its Qt/QML runtime, recursively closes
DLL dependencies, and emits a 7-Zip self-extracting executable under dist.
Supported applications: PowerCommTools, PowerComm104, PowerComm61850,
PowerCommModbus or PowerComm103. Use -RequireCompleteSuite with PowerCommTools
to require all six workbench child programs, including PowerComm103.
Use -CompareCompression to compare mx5 and mx9 on one staged payload,
verify both temporary packages, and write reports without replacing an EXE.

.EXAMPLE
powershell -ExecutionPolicy Bypass -File packaging/package_standalone_windows.ps1

.EXAMPLE
powershell -ExecutionPolicy Bypass -File packaging/package_standalone_windows.ps1 -App PowerComm104

.EXAMPLE
powershell -ExecutionPolicy Bypass -File packaging/package_standalone_windows.ps1 -App PowerCommTools -Build
#>
[CmdletBinding()]
param(
    [ValidateSet('PowerCommTools', 'PowerComm104', 'PowerComm61850', 'PowerCommModbus', 'PowerComm103')]
    [string]$App = 'PowerCommTools',
    [switch]$Build,
    [switch]$RequireCompleteSuite,
    [ValidateRange(1, 1024)]
    [int]$Jobs = [Environment]::ProcessorCount,
    [ValidateSet(0, 1, 3, 5, 7, 9)]
    [int]$CompressionLevel = 5,
    [switch]$CompareCompression,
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
            # Enqueue each copied dependency so the same pass closes the graph.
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

function Set-PctExecutableIcon {
    param([string]$Executable, [string]$Icon)

    # Edit a temporary SFX copy before appending the archive: updating resources
    # after concatenation can discard the 7-Zip overlay.
    if (-not ('PctSfxIcon' -as [type])) {
        Add-Type -TypeDefinition @'
using System;
using System.Collections.Generic;
using System.ComponentModel;
using System.IO;
using System.Runtime.InteropServices;

public static class PctSfxIcon {
    private delegate bool NameCallback(IntPtr module, IntPtr type, IntPtr name, IntPtr parameter);
    private delegate bool LanguageCallback(IntPtr module, IntPtr type, IntPtr name, ushort language, IntPtr parameter);
    [DllImport("kernel32.dll", CharSet = CharSet.Unicode, SetLastError = true)]
    private static extern IntPtr LoadLibraryEx(string file, IntPtr fileHandle, uint flags);
    [DllImport("kernel32.dll", SetLastError = true)]
    private static extern bool FreeLibrary(IntPtr module);
    [DllImport("kernel32.dll", CharSet = CharSet.Unicode, SetLastError = true)]
    private static extern bool EnumResourceNames(IntPtr module, IntPtr type, NameCallback callback, IntPtr parameter);
    [DllImport("kernel32.dll", CharSet = CharSet.Unicode, SetLastError = true)]
    private static extern bool EnumResourceLanguages(IntPtr module, IntPtr type, IntPtr name, LanguageCallback callback, IntPtr parameter);
    [DllImport("kernel32.dll", CharSet = CharSet.Unicode, SetLastError = true)]
    private static extern IntPtr BeginUpdateResource(string file, bool deleteExisting);
    [DllImport("kernel32.dll", CharSet = CharSet.Unicode, SetLastError = true)]
    private static extern bool UpdateResource(IntPtr update, IntPtr type, IntPtr name, ushort language, byte[] data, uint size);
    [DllImport("kernel32.dll", SetLastError = true)]
    private static extern bool EndUpdateResource(IntPtr update, bool discard);
    [DllImport("shell32.dll", CharSet = CharSet.Unicode)]
    private static extern void SHChangeNotify(uint eventId, uint flags, string item1, IntPtr item2);

    public static void NotifyIconChanged(string executable) {
        // Tell Explorer that an existing path now has new file resources.
        SHChangeNotify(0x00002000, 0x0005, executable, IntPtr.Zero);
    }

    private sealed class ResourceName {
        public int Id;
        public string Text;
        public List<ushort> Languages = new List<ushort>();
    }

    private static List<ResourceName> GetNames(IntPtr module, int type) {
        var names = new List<ResourceName>();
        NameCallback callback = delegate(IntPtr m, IntPtr t, IntPtr name, IntPtr p) {
            var item = new ResourceName();
            if (((ulong)name.ToInt64() >> 16) == 0) item.Id = name.ToInt32();
            else item.Text = Marshal.PtrToStringUni(name);
            LanguageCallback languages = delegate(IntPtr lm, IntPtr lt, IntPtr ln, ushort language, IntPtr lp) {
                item.Languages.Add(language);
                return true;
            };
            if (!EnumResourceLanguages(m, t, name, languages, IntPtr.Zero))
                throw new Win32Exception(Marshal.GetLastWin32Error());
            names.Add(item);
            return true;
        };
        if (!EnumResourceNames(module, (IntPtr)type, callback, IntPtr.Zero)) {
            int error = Marshal.GetLastWin32Error();
            if (error != 1813 && error != 1812) throw new Win32Exception(error);
        }
        return names;
    }

    private static void Put(IntPtr update, int type, IntPtr name, ushort language, byte[] data) {
        if (!UpdateResource(update, (IntPtr)type, name, language, data, data == null ? 0 : (uint)data.Length))
            throw new Win32Exception(Marshal.GetLastWin32Error());
    }

    public static void Apply(string executable, string icon) {
        byte[] ico = File.ReadAllBytes(icon);
        if (ico.Length < 6 || BitConverter.ToUInt16(ico, 0) != 0 || BitConverter.ToUInt16(ico, 2) != 1)
            throw new InvalidDataException("Invalid ICO header.");
        int count = BitConverter.ToUInt16(ico, 4);
        if (count == 0 || 6 + count * 16 > ico.Length) throw new InvalidDataException("Invalid ICO directory.");

        IntPtr module = LoadLibraryEx(executable, IntPtr.Zero, 2);
        if (module == IntPtr.Zero) throw new Win32Exception(Marshal.GetLastWin32Error());
        List<ResourceName> groups;
        List<ResourceName> icons;
        try { groups = GetNames(module, 14); icons = GetNames(module, 3); }
        finally { FreeLibrary(module); }
        var used = new HashSet<int>();
        foreach (var item in icons) if (item.Text == null) used.Add(item.Id);

        IntPtr update = BeginUpdateResource(executable, false);
        if (update == IntPtr.Zero) throw new Win32Exception(Marshal.GetLastWin32Error());
        bool committed = false;
        try {
            foreach (var group in groups) {
                IntPtr name = group.Text == null ? (IntPtr)group.Id : Marshal.StringToHGlobalUni(group.Text);
                try { foreach (ushort language in group.Languages) Put(update, 14, name, language, null); }
                finally { if (group.Text != null) Marshal.FreeHGlobal(name); }
            }
            using (var stream = new MemoryStream())
            using (var writer = new BinaryWriter(stream)) {
                writer.Write((ushort)0); writer.Write((ushort)1); writer.Write((ushort)count);
                int id = 1;
                for (int i = 0; i < count; ++i) {
                    int entry = 6 + i * 16;
                    uint size = BitConverter.ToUInt32(ico, entry + 8);
                    uint offset = BitConverter.ToUInt32(ico, entry + 12);
                    if (size == 0 || (ulong)offset + size > (ulong)ico.Length || size > Int32.MaxValue)
                        throw new InvalidDataException("Invalid ICO image.");
                    while (id <= UInt16.MaxValue && used.Contains(id)) ++id;
                    if (id > UInt16.MaxValue) throw new InvalidDataException("No free icon resource IDs.");
                    byte[] image = new byte[(int)size];
                    Buffer.BlockCopy(ico, (int)offset, image, 0, image.Length);
                    Put(update, 3, (IntPtr)id, 0, image);
                    writer.Write(ico, entry, 12);
                    writer.Write((ushort)id);
                    used.Add(id++);
                }
                writer.Flush();
                Put(update, 14, (IntPtr)1, 0, stream.ToArray());
            }
            if (!EndUpdateResource(update, false)) throw new Win32Exception(Marshal.GetLastWin32Error());
            committed = true;
        } finally { if (!committed) EndUpdateResource(update, true); }
    }
}
'@
    }
    [PctSfxIcon]::Apply($Executable, $Icon)
}

function New-PctPayloadArchive {
    param([string]$SevenZip, [string]$PackageRoot, [string]$ArchivePath,
        [int]$Level, [string[]]$RequiredPaths)

    $timer = [Diagnostics.Stopwatch]::StartNew()
    Push-Location $packageRoot
    try {
        $archiveResult = Invoke-PctNativeCommand -FilePath $SevenZip `
            -ArgumentList @('a', '-t7z', "-mx$Level", $ArchivePath, '*') -Quiet
        if ($archiveResult.ExitCode -ne 0) {
            throw "7-Zip compression failed:`n$($archiveResult.Output -join "`n")"
        }
    } finally {
        Pop-Location
    }

    $timer.Stop()

    if ($RequiredPaths.Count -gt 0) {
        Write-PctStep 'Check the workbench and all six tools in the archive'
        $listing = Invoke-PctNativeCommand -FilePath $SevenZip -ArgumentList @('l', '-slt', $ArchivePath) -Quiet
        if ($listing.ExitCode -ne 0) { throw "Could not list the suite archive:`n$($listing.Output -join "`n")" }
        $archivedPaths = @($listing.Output | ForEach-Object {
            if ($_ -match '^Path = (.+)$') { $Matches[1].Replace('\', '/') }
        })
        foreach ($requiredPath in $RequiredPaths) {
            if ($requiredPath -notin $archivedPaths) {
                throw "The suite archive is missing '$requiredPath'."
            }
        }
    }
    $timer.Elapsed.TotalSeconds
}

function Write-PctCompressionComparison {
    param([string]$SevenZip, [string]$PackageRoot, [string]$WorkRoot,
        [string]$OutDir, [string]$ReportName, [string[]]$RequiredPaths,
        [string]$IconSfxModule, [string]$ConfigPath)

    $rows = @(Get-ChildItem -LiteralPath $PackageRoot -Recurse -File -Force |
        Sort-Object -Property @{ Expression = 'Length'; Descending = $true }, FullName |
        ForEach-Object {
            [pscustomobject]@{
                Bytes = $_.Length
                Path = $_.FullName.Substring($PackageRoot.Length + 1).Replace('\', '/')
            }
        })

    $measurements = foreach ($level in @(5, 9)) {
        Write-PctStep "Compare 7-Zip compression level ${level}"
        $archive = Join-Path $WorkRoot "payload-mx${level}.7z"
        $seconds = New-PctPayloadArchive -SevenZip $SevenZip -PackageRoot $PackageRoot `
            -ArchivePath $archive -Level $level -RequiredPaths $RequiredPaths
        $candidate = Join-Path $WorkRoot "candidate-mx${level}.exe"
        Join-PctFiles -InputFiles @($IconSfxModule, $ConfigPath, $archive) -OutputFile $candidate
        $result = Invoke-PctNativeCommand -FilePath $SevenZip -ArgumentList @('t', $candidate) -Quiet
        if ($result.ExitCode -ne 0) {
            throw "Compression level ${level}: single-file archive failed verification:`n$($result.Output -join "`n")"
        }
        [pscustomobject]@{
            Level = $level
            Bytes = (Get-Item -LiteralPath $candidate).Length
            Seconds = $seconds
        }
    }

    $baseline = $measurements[0]
    $savedBytes = $baseline.Bytes - $measurements[1].Bytes
    $summary = @(
        ('Uncompressed payload: {0:N2} MiB ({1} files)' -f (($rows | Measure-Object Bytes -Sum).Sum / 1MB), $rows.Count)
        foreach ($measurement in $measurements) {
            'mx{0}: {1:N2} MiB ({2} bytes), compression {3:N2} s' -f $measurement.Level,
                ($measurement.Bytes / 1MB), $measurement.Bytes, $measurement.Seconds
        }
        ('mx9 savings vs mx5: {0:N2} MiB ({1:P2}; {2} bytes)' -f ($savedBytes / 1MB),
            ($savedBytes / $baseline.Bytes), $savedBytes)
    )

    New-Item -ItemType Directory -Path $OutDir -Force | Out-Null
    $inventoryPath = Join-Path $OutDir "${ReportName}_payload-size.csv"
    $summaryPath = Join-Path $OutDir "${ReportName}_compression-comparison.txt"
    $rows | Export-Csv -LiteralPath $inventoryPath -NoTypeInformation -Encoding UTF8
    $summary | Set-Content -LiteralPath $summaryPath -Encoding UTF8
    $summary | ForEach-Object { Write-Host $_ }
    Write-Host "Summary: $summaryPath"
    Write-Host "File sizes: $inventoryPath"
    Write-Host 'The existing standalone EXE was not changed.'
}

if (-not $RepoRoot) { $RepoRoot = Split-Path -Parent $PSScriptRoot }
$RepoRoot = [IO.Path]::GetFullPath($RepoRoot)
if (-not $InstallDir) { $InstallDir = Join-Path $RepoRoot 'install\windows-msvc-release' }
if (-not $OutDir) { $OutDir = Join-Path $RepoRoot 'dist' }
$InstallDir = [IO.Path]::GetFullPath($InstallDir)
$OutDir = [IO.Path]::GetFullPath($OutDir)

if ($RequireCompleteSuite -and $App -ne 'PowerCommTools') {
    throw '-RequireCompleteSuite is only valid for PowerCommTools.'
}

if ($Build) {
    Write-PctStep 'Configure, build and install Windows Release'
    $cmake = (Get-Command cmake.exe -ErrorAction Stop).Source
    $buildDir = Join-Path $RepoRoot '.build\windows-msvc-release'
    $cacheCheckScript = Join-Path $RepoRoot 'cmake\windowsbuildcache.cmake'
    $toolchainCleanMarker = Join-Path $buildDir '.toolchain-clean-required'
    Push-Location $RepoRoot
    try {
        $cacheCheck = Invoke-PctNativeCommand -FilePath $cmake `
            -ArgumentList @("-DBUILD_DIR:PATH=$buildDir", '-P', $cacheCheckScript)
        if ($cacheCheck.ExitCode -ne 0) { throw 'CMake toolchain cache check failed.' }

        $configureArguments = @('--preset', 'windows-msvc-release')
        $buildArguments = @('--build', '--preset', 'windows-msvc-release', '--parallel', $Jobs.ToString())
        if ($RequireCompleteSuite) {
            # Override stale cache switches and the shorter list of targets in the generic preset.
            $configureArguments += @('-DPOWERCOMMTOOLS_BUILD_SUITE=ON',
                '-DPOWERCOMMTOOLS_BUILD_IEC104_APP=ON', '-DPOWERCOMMTOOLS_BUILD_IEC61850_APP=ON',
                '-DPOWERCOMMTOOLS_BUILD_MODBUS_APP=ON', '-DPOWERCOMMTOOLS_BUILD_IEC103_APP=ON')
            $buildArguments += @('--target', 'powercommtools', 'powercomm104', 'powercomm61850',
                'powercommmodbus', 'powercomm103', 'powercommfiles', 'powercommnetwork')
        }
        $configureResult = Invoke-PctNativeCommand -FilePath $cmake -ArgumentList $configureArguments
        if ($configureResult.ExitCode -ne 0) { throw 'CMake configure failed.' }
        $cleanRequired = Test-Path -LiteralPath $toolchainCleanMarker -PathType Leaf
        if ($cleanRequired) {
            Write-PctStep 'Clean stale build outputs and rebuild with the current MSVC toolchain'
            $buildArguments += '--clean-first'
        }
        $buildResult = Invoke-PctNativeCommand -FilePath $cmake -ArgumentList $buildArguments
        if ($buildResult.ExitCode -ne 0) { throw 'CMake Release build failed.' }
        if ($cleanRequired) { Remove-Item -LiteralPath $toolchainCleanMarker }
        $installResult = Invoke-PctNativeCommand -FilePath $cmake `
            -ArgumentList @('--install', $buildDir, '--config',
                'Release', '--prefix', $InstallDir)
        if ($installResult.ExitCode -ne 0) { throw 'CMake Release install failed.' }
    } finally {
        Pop-Location
    }
}

$applications = @($App)
if ($App -eq 'PowerCommTools') {
    $applications += @('PowerComm104', 'PowerComm61850', 'PowerCommModbus', 'PowerCommFiles', 'PowerCommNetwork')
    if ($RequireCompleteSuite -or (Test-Path -LiteralPath (Join-Path $InstallDir 'bin\PowerComm103.exe') -PathType Leaf)) {
        $applications += 'PowerComm103'
    }
    $libreDwgRuntime = Join-Path $InstallDir 'libexec\libredwg'
    if (-not (Test-Path -LiteralPath (Join-Path $libreDwgRuntime 'dwg2dxf.exe') -PathType Leaf)) {
        throw "Installed LibreDWG runtime not found: $libreDwgRuntime. Run cmake --install first or pass -Build."
    }
}
foreach ($executable in $applications) {
    $application = Join-Path $InstallDir "bin\$executable.exe"
    if (-not (Test-Path -LiteralPath $application -PathType Leaf)) {
        throw "Installed Release application not found: $application. Run cmake --install first or pass -Build."
    }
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
$iconFile = switch ($App) {
    'PowerCommTools' { 'app.ico' }
    'PowerComm104' { 'powercomm104.ico' }
    'PowerComm61850' { 'powercomm61850.ico' }
    'PowerCommModbus' { 'powercommmodbus.ico' }
    'PowerComm103' { 'powercomm103.ico' }
}
$iconPath = Join-Path $RepoRoot "src\resources\icons\$iconFile"
if (-not (Test-Path -LiteralPath $iconPath -PathType Leaf)) {
    throw "Application icon not found: $iconPath"
}
$deployTool = Join-Path $QtBin 'windeployqt6.exe'
if (-not (Test-Path -LiteralPath $deployTool -PathType Leaf)) {
    $deployTool = Join-Path $QtBin 'windeployqt.exe'
}

$stagingPrefix = $App.ToLowerInvariant()
Write-Host ("   Applications: " + ($applications -join ", "))
Write-Host "   Qt bin      : $QtBin"
Write-Host "   SFX module  : $SfxModule"

$temporaryId = [Guid]::NewGuid().ToString('N')
$packageRoot = Join-Path ([IO.Path]::GetTempPath()) "${stagingPrefix}_pkg_$temporaryId"
$workRoot = Join-Path ([IO.Path]::GetTempPath()) "${stagingPrefix}_sfx_$temporaryId"

try {
    Write-PctStep "Stage the $App runtime"
    New-Item -ItemType Directory -Path $packageRoot -Force | Out-Null
    New-Item -ItemType Directory -Path $workRoot -Force | Out-Null
    $stagedApplications = foreach ($executable in $applications) {
        $stagedApplication = Join-Path $packageRoot "$executable.exe"
        Copy-Item -LiteralPath (Join-Path $InstallDir "bin\$executable.exe") -Destination $stagedApplication
        $stagedApplication
    }
    if ($App -eq 'PowerCommTools') {
        $runtimeDirectory = Join-Path $packageRoot 'libexec\libredwg'
        New-Item -ItemType Directory -Path $runtimeDirectory -Force | Out-Null
        Copy-Item -Path (Join-Path $libreDwgRuntime '*') -Destination $runtimeDirectory -Recurse -Force

        # The suite redistributes LibreDWG binaries and the matching vendored source.
        $libreDwgSource = Join-Path $RepoRoot '3rdparty\libredwg'
        $noticeDirectory = Join-Path $packageRoot '3rdparty\libredwg'
        New-Item -ItemType Directory -Path $noticeDirectory -Force | Out-Null
        Copy-Item -LiteralPath (Join-Path $libreDwgSource 'README.md') -Destination $noticeDirectory
        $tar = (Get-Command tar.exe -ErrorAction Stop).Source
        $sourceArchive = Join-Path $noticeDirectory 'libredwg-0.13.4-vendored.tar.gz'
        $tarResult = Invoke-PctNativeCommand -FilePath $tar -ArgumentList @('-czf', $sourceArchive, '-C', $libreDwgSource, '.') -Quiet
        if ($tarResult.ExitCode -ne 0) { throw "LibreDWG source archive failed:`n$($tarResult.Output -join "`n")" }
    }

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
    foreach ($stagedApplication in $stagedApplications) {
        $deployResult = Invoke-PctNativeCommand -FilePath $deployTool `
            -ArgumentList @('--release', '--no-compiler-runtime', '--verbose', '0',
                '--qmldir', (Join-Path $RepoRoot 'src'), $stagedApplication) -Quiet
        if ($deployResult.ExitCode -ne 0) {
            throw "windeployqt failed ($stagedApplication):`n$($deployResult.Output -join "`n")"
        }
    }

    Write-PctStep 'Collect and validate the recursive DLL dependency closure'
    $runtimeEntries = @($stagedApplications) + @(
        Get-ChildItem -LiteralPath $packageRoot -Filter '*.dll' -Recurse -File |
            ForEach-Object { $_.FullName }
    )
    Copy-PctRuntimeDependencies -EntryFiles $runtimeEntries -Destination $packageRoot `
        -SearchDirectories @((Join-Path $InstallDir 'bin'), $QtBin) -DumpbinPath $Dumpbin

    $requiredPaths = @()
    if ($RequireCompleteSuite) {
        $requiredPaths = @($applications | ForEach-Object { "$_.exe" }) + @('libexec/libredwg/dwg2dxf.exe')
    }

    if (-not $CompareCompression) {
        Write-PctStep 'Create the 7-Zip single-file self-extractor'
        $archivePath = Join-Path $workRoot "$stagingPrefix.7z"
        $null = New-PctPayloadArchive -SevenZip $SevenZip -PackageRoot $packageRoot `
            -ArchivePath $archivePath -Level $CompressionLevel -RequiredPaths $requiredPaths
    }

    $configPath = Join-Path $workRoot 'sfxconfig.txt'
    $runProgram = "$App.exe"
    if ($App -in @('PowerComm104', 'PowerCommTools')) {
        $runProgram += ' --self-extracting'
    }
    $configLines = @(
        ';!@Install@!UTF-8!',
        "Title=`"$App $Version`"",
        'Progress="no"',
        "RunProgram=`"$runProgram`"",
        ';!@InstallEnd@!'
    )
    $configText = ($configLines -join "`r`n") + "`r`n"
    [IO.File]::WriteAllText($configPath, $configText, (New-Object Text.UTF8Encoding($false)))

    $iconSfxModule = Join-Path $workRoot 'icon.sfx'
    Copy-Item -LiteralPath $SfxModule -Destination $iconSfxModule
    Set-PctExecutableIcon -Executable $iconSfxModule -Icon $iconPath

    if ($CompareCompression) {
        Write-PctCompressionComparison -SevenZip $SevenZip -PackageRoot $packageRoot `
            -WorkRoot $workRoot -OutDir $OutDir -ReportName "${App}_${Version}" `
            -RequiredPaths $requiredPaths -IconSfxModule $iconSfxModule -ConfigPath $configPath
        return
    }

    New-Item -ItemType Directory -Path $OutDir -Force | Out-Null
    $standaloneExecutable = Join-Path $OutDir "${App}_${Version}_standalone.exe"
    if (Test-Path -LiteralPath $standaloneExecutable) {
        Remove-Item -LiteralPath $standaloneExecutable -Force
    }
    Join-PctFiles -InputFiles @($iconSfxModule, $configPath, $archivePath) `
        -OutputFile $standaloneExecutable

    Write-PctStep 'Verify the single-file archive'
    $verifyResult = Invoke-PctNativeCommand -FilePath $SevenZip `
        -ArgumentList @('t', $standaloneExecutable) -Quiet
    if ($verifyResult.ExitCode -ne 0) {
        Remove-Item -LiteralPath $standaloneExecutable -Force
        throw "The generated single-file archive failed verification:`n$($verifyResult.Output -join "`n")"
    }

    [PctSfxIcon]::NotifyIconChanged($standaloneExecutable)

    $outputSize = (Get-Item -LiteralPath $standaloneExecutable).Length
    Write-Host ''
    Write-Host "$App single-file package created:" -ForegroundColor Green
    Write-Host "  $standaloneExecutable"
    Write-Host ('  Size: {0:N1} MiB' -f ($outputSize / 1MB))
} finally {
    Remove-PctTemporaryDirectory -Path $workRoot
    Remove-PctTemporaryDirectory -Path $packageRoot
}
