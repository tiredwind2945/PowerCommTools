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

$applications = @('PowerCommTools', 'PowerComm104', 'PowerComm61850', 'PowerCommModbus', 'PowerCommFiles', 'PowerCommNetwork')
if (Test-Path -LiteralPath (Join-Path $InstallDir 'bin\PowerComm103.exe') -PathType Leaf) {
    $applications += 'PowerComm103'
}
$deployTool = Join-Path $QtBin 'windeployqt6.exe'
foreach ($app in $applications) {
    $application = Join-Path $InstallDir "bin\$app.exe"
    if (-not (Test-Path -LiteralPath $application -PathType Leaf)) {
        throw "未找到已安装的 Release 程序：$application。请先构建并执行 cmake --install。"
    }
}
if (-not (Test-Path -LiteralPath $deployTool)) { $deployTool = Join-Path $QtBin 'windeployqt.exe' }
if (-not (Test-Path -LiteralPath $deployTool)) { throw "未找到 windeployqt：$QtBin" }

if (-not $LibreDwgRuntimeDir) {
    $installedRuntime = Join-Path $InstallDir 'libexec\libredwg'
    if (Test-Path -LiteralPath (Join-Path $installedRuntime 'dwg2dxf.exe')) {
        $LibreDwgRuntimeDir = $installedRuntime
    } else {
        throw "安装目录中没有源码构建的 dwg2dxf.exe：$installedRuntime。请重新构建并执行 cmake --install。"
    }
}
if (-not (Test-Path -LiteralPath (Join-Path $LibreDwgRuntimeDir 'dwg2dxf.exe'))) {
    throw "LibreDWG 运行时目录中没有 dwg2dxf.exe：$LibreDwgRuntimeDir"
}

$libreDwgVersion = '0.13.4'
$libreDwgSourceDir = Join-Path $repoRoot '3rdparty\libredwg'
if (-not (Test-Path -LiteralPath (Join-Path $libreDwgSourceDir 'COPYING'))) {
    throw "未找到随项目维护的 LibreDWG 源码：$libreDwgSourceDir"
}
$dependencyCache = Join-Path $repoRoot ".build\dependencies\libredwg-$libreDwgVersion"
$sourceArchive = Join-Path $dependencyCache "libredwg-$libreDwgVersion-vendored.tar.gz"
New-Item -ItemType Directory -Path $dependencyCache -Force | Out-Null
if (Test-Path -LiteralPath $sourceArchive) {
    Remove-Item -LiteralPath $sourceArchive -Force
}
tar -czf $sourceArchive -C $libreDwgSourceDir .
if ($LASTEXITCODE -ne 0) { throw 'LibreDWG 源码归档生成失败。' }

$version = '0.1.0'
$packageRoot = Join-Path $OutputDir "PowerCommTools_$version"
if (Test-Path -LiteralPath $packageRoot) { Remove-Item -LiteralPath $packageRoot -Recurse -Force }
New-Item -ItemType Directory -Path $packageRoot -Force | Out-Null
foreach ($app in $applications) {
    Copy-Item -LiteralPath (Join-Path $InstallDir "bin\$app.exe") -Destination $packageRoot
    & $deployTool --release --qmldir (Join-Path $repoRoot 'src') (Join-Path $packageRoot "$app.exe")
    if ($LASTEXITCODE -ne 0) { throw "windeployqt 执行失败：$app" }
}

$libreDwgPackageDir = Join-Path $packageRoot 'libexec\libredwg'
New-Item -ItemType Directory -Path $libreDwgPackageDir -Force | Out-Null
Copy-Item -Path (Join-Path $LibreDwgRuntimeDir '*') -Destination $libreDwgPackageDir -Recurse -Force
$libreDwgNoticeDir = Join-Path $packageRoot '3rdparty\libredwg'
New-Item -ItemType Directory -Path $libreDwgNoticeDir -Force | Out-Null
Copy-Item -LiteralPath (Join-Path $repoRoot '3rdparty\libredwg\README.md') -Destination $libreDwgNoticeDir
Copy-Item -LiteralPath $sourceArchive -Destination $libreDwgNoticeDir

$archive = Join-Path $OutputDir "PowerCommTools_${version}_windows_x64.zip"
if (Test-Path -LiteralPath $archive) { Remove-Item -LiteralPath $archive -Force }
Compress-Archive -Path (Join-Path $packageRoot '*') -DestinationPath $archive -Force
Write-Host "发布包已生成：$archive"
