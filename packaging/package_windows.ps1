[CmdletBinding()]
param(
    [string]$InstallDir = "",
    [string]$OutputDir = "",
    [string]$QtBin = "",
    [string]$Version = "",
    [string]$LibreDwgRuntimeDir = ""
)

$ErrorActionPreference = 'Stop'
$repoRoot = Split-Path -Parent $PSScriptRoot
if (-not $InstallDir) { $InstallDir = Join-Path $repoRoot 'install\windows-msvc-release' }
if (-not $OutputDir) { $OutputDir = Join-Path $repoRoot 'dist' }
if (-not $Version) { $Version = '0.1.0' }

# 四个入口共享同一套 Qt 运行库与 QML 模块，统一收集到一个自包含目录。
$apps = @('PowerCommTools', 'PowerComm104', 'PowerComm61850', 'PowerCommModbus')

# windeployqt 解析顺序：显式 -QtBin → PATH 中的 Qt 部署工具（CI 容器由镜像提供）。
function Resolve-WindeployQt {
    param([string]$QtBinDir)
    $candidates = @('windeployqt6.exe', 'windeployqt.exe')
    if ($QtBinDir) {
        foreach ($name in $candidates) {
            $candidate = Join-Path $QtBinDir $name
            if (Test-Path -LiteralPath $candidate) { return $candidate }
        }
    }
    foreach ($name in $candidates) {
        $command = Get-Command $name -ErrorAction SilentlyContinue
        if ($command) { return $command.Source }
    }
    return $null
}

$missingApps = @()
foreach ($app in $apps) {
    if (-not (Test-Path -LiteralPath (Join-Path $InstallDir "bin\$app.exe"))) {
        $missingApps += $app
    }
}
if ($missingApps -contains 'PowerCommTools') {
    throw "未找到已安装的 Release 程序：$InstallDir\bin\PowerCommTools.exe。请先构建并执行 cmake --install。"
}
if ($missingApps.Count -gt 0) {
    Write-Warning "以下入口未安装，将从发布包中跳过：$($missingApps -join ', ')"
}

$deployTool = Resolve-WindeployQt -QtBinDir $QtBin
if (-not $deployTool) {
    throw "未找到 windeployqt；请通过 -QtBin 指定 Qt 的 bin 目录，或把 Qt 的 bin 目录加入 PATH。"
}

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

$packageRoot = Join-Path $OutputDir "PowerCommTools_$Version"
if (Test-Path -LiteralPath $packageRoot) { Remove-Item -LiteralPath $packageRoot -Recurse -Force }
New-Item -ItemType Directory -Path $packageRoot -Force | Out-Null

# windeployqt 扫描整个 QML 源码根，四个入口引用的项目 QML 模块与 Qt QML 模块都会覆盖；
# 同一目录重复收集的 Qt 运行库、插件和 QML 模块自动复用。
$qmlDir = Join-Path $repoRoot 'src'
foreach ($app in $apps) {
    $application = Join-Path $InstallDir "bin\$app.exe"
    if (-not (Test-Path -LiteralPath $application)) { continue }

    $packagedApplication = Join-Path $packageRoot "$app.exe"
    Copy-Item -LiteralPath $application -Destination $packagedApplication

    & $deployTool --release --qmldir $qmlDir $packagedApplication
    if ($LASTEXITCODE -ne 0) { throw "windeployqt 执行失败：$app" }
}

$libreDwgPackageDir = Join-Path $packageRoot 'libexec\libredwg'
New-Item -ItemType Directory -Path $libreDwgPackageDir -Force | Out-Null
Copy-Item -Path (Join-Path $LibreDwgRuntimeDir '*') -Destination $libreDwgPackageDir -Recurse -Force
$libreDwgNoticeDir = Join-Path $packageRoot '3rdparty\libredwg'
New-Item -ItemType Directory -Path $libreDwgNoticeDir -Force | Out-Null
Copy-Item -LiteralPath (Join-Path $repoRoot '3rdparty\libredwg\README.md') -Destination $libreDwgNoticeDir
Copy-Item -LiteralPath $sourceArchive -Destination $libreDwgNoticeDir

$archive = Join-Path $OutputDir "PowerCommTools_${Version}_windows_x64.zip"
if (Test-Path -LiteralPath $archive) { Remove-Item -LiteralPath $archive -Force }
Compress-Archive -Path (Join-Path $packageRoot '*') -DestinationPath $archive -Force
Write-Host "发布包已生成：$archive"
