[CmdletBinding()]
param(
    [string]$InstallDir = "",
    [string]$OutputDir = "",
    [string]$QtBin = "C:\Qt\6.10.0\msvc2022_64\bin",
    [string]$LibreDwgRuntimeDir = ""
)

$ErrorActionPreference = 'Stop'
$repoRoot = Split-Path -Parent $PSScriptRoot
if (-not $InstallDir) { $InstallDir = Join-Path $repoRoot 'install\windows-msvc-release' }
if (-not $OutputDir) { $OutputDir = Join-Path $repoRoot 'dist' }

$application = Join-Path $InstallDir 'bin\PowerCommTools.exe'
$deployTool = Join-Path $QtBin 'windeployqt6.exe'
if (-not (Test-Path -LiteralPath $application)) {
    throw "未找到已安装的 Release 程序：$application。请先构建并执行 cmake --install。"
}
if (-not (Test-Path -LiteralPath $deployTool)) { $deployTool = Join-Path $QtBin 'windeployqt.exe' }
if (-not (Test-Path -LiteralPath $deployTool)) { throw "未找到 windeployqt：$QtBin" }

$libreDwgVersion = '0.13.4'
$libreDwgBinaryHash = 'CB46BCE034296E91CB1A982CD53EC1928B11F4F7F70512DD21513A27959688B5'
$libreDwgSourceHash = '7E153EA4DAC4CBF3DC9C50B9EF7A5604E09CDD4C5520BCF8017877BBE1422CD5'
$dependencyCache = Join-Path $repoRoot ".build\dependencies\libredwg-$libreDwgVersion"
$binaryArchive = Join-Path $dependencyCache "libredwg-$libreDwgVersion-win64.zip"
$sourceArchive = Join-Path $dependencyCache "libredwg-$libreDwgVersion.tar.xz"

function Get-VerifiedDownload([string]$Uri, [string]$Path, [string]$Sha256) {
    if (-not (Test-Path -LiteralPath $Path)) {
        New-Item -ItemType Directory -Path (Split-Path -Parent $Path) -Force | Out-Null
        Invoke-WebRequest -Uri $Uri -OutFile $Path
    }
    $actualHash = (Get-FileHash -LiteralPath $Path -Algorithm SHA256).Hash
    if ($actualHash -ne $Sha256) {
        throw "依赖文件校验失败：$Path`n预期：$Sha256`n实际：$actualHash"
    }
}

if (-not $LibreDwgRuntimeDir) {
    $installedRuntime = Join-Path $InstallDir 'libexec\libredwg'
    if (Test-Path -LiteralPath (Join-Path $installedRuntime 'dwg2dxf.exe')) {
        $LibreDwgRuntimeDir = $installedRuntime
    } else {
        $LibreDwgRuntimeDir = Join-Path $dependencyCache 'runtime'
        if (-not (Test-Path -LiteralPath (Join-Path $LibreDwgRuntimeDir 'dwg2dxf.exe'))) {
            Get-VerifiedDownload `
                "https://github.com/LibreDWG/libredwg/releases/download/$libreDwgVersion/libredwg-$libreDwgVersion-win64.zip" `
                $binaryArchive $libreDwgBinaryHash
            if (Test-Path -LiteralPath $LibreDwgRuntimeDir) {
                Remove-Item -LiteralPath $LibreDwgRuntimeDir -Recurse -Force
            }
            Expand-Archive -LiteralPath $binaryArchive -DestinationPath $LibreDwgRuntimeDir -Force
        }
    }
}
if (-not (Test-Path -LiteralPath (Join-Path $LibreDwgRuntimeDir 'dwg2dxf.exe'))) {
    throw "LibreDWG 运行时目录中没有 dwg2dxf.exe：$LibreDwgRuntimeDir"
}
Get-VerifiedDownload `
    "https://github.com/LibreDWG/libredwg/releases/download/$libreDwgVersion/libredwg-$libreDwgVersion.tar.xz" `
    $sourceArchive $libreDwgSourceHash

$version = '0.1.0'
$packageRoot = Join-Path $OutputDir "PowerCommTools_$version"
if (Test-Path -LiteralPath $packageRoot) { Remove-Item -LiteralPath $packageRoot -Recurse -Force }
New-Item -ItemType Directory -Path $packageRoot -Force | Out-Null
Copy-Item -LiteralPath $application -Destination $packageRoot

& $deployTool --release --qmldir (Join-Path $repoRoot 'src\qml') (Join-Path $packageRoot 'PowerCommTools.exe')
if ($LASTEXITCODE -ne 0) { throw 'windeployqt 执行失败。' }

$libreDwgPackageDir = Join-Path $packageRoot 'libexec\libredwg'
New-Item -ItemType Directory -Path $libreDwgPackageDir -Force | Out-Null
Copy-Item -Path (Join-Path $LibreDwgRuntimeDir '*') -Destination $libreDwgPackageDir -Recurse -Force
$libreDwgNoticeDir = Join-Path $packageRoot 'third_party\libredwg'
New-Item -ItemType Directory -Path $libreDwgNoticeDir -Force | Out-Null
Copy-Item -LiteralPath (Join-Path $repoRoot 'third_party\libredwg\README.md') -Destination $libreDwgNoticeDir
Copy-Item -LiteralPath $sourceArchive -Destination $libreDwgNoticeDir

$archive = Join-Path $OutputDir "PowerCommTools_${version}_windows_x64.zip"
if (Test-Path -LiteralPath $archive) { Remove-Item -LiteralPath $archive -Force }
Compress-Archive -Path (Join-Path $packageRoot '*') -DestinationPath $archive -Force
Write-Host "发布包已生成：$archive"
