[CmdletBinding()]
param(
    [string]$InstallDir = "",
    [string]$OutputDir = "",
    [string]$QtBin = "C:\Qt\6.10.0\msvc2022_64\bin"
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

$version = '0.1.0'
$packageRoot = Join-Path $OutputDir "PowerCommTools_$version"
if (Test-Path -LiteralPath $packageRoot) { Remove-Item -LiteralPath $packageRoot -Recurse -Force }
New-Item -ItemType Directory -Path $packageRoot -Force | Out-Null
Copy-Item -LiteralPath $application -Destination $packageRoot

& $deployTool --release --qmldir (Join-Path $repoRoot 'src\qml') (Join-Path $packageRoot 'PowerCommTools.exe')
if ($LASTEXITCODE -ne 0) { throw 'windeployqt 执行失败。' }

$archive = Join-Path $OutputDir "PowerCommTools_${version}_windows_x64.zip"
if (Test-Path -LiteralPath $archive) { Remove-Item -LiteralPath $archive -Force }
Compress-Archive -Path (Join-Path $packageRoot '*') -DestinationPath $archive -Force
Write-Host "发布包已生成：$archive"
