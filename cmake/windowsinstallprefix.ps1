param(
    [Parameter(Mandatory = $true)] [string]$InstallDir,
    [Parameter(Mandatory = $true)] [ValidateSet('Release', 'Debug')] [string]$Configuration,
    [Parameter(Mandatory = $true)] [string]$Applications,
    [switch]$AllowAlternate
)

$ErrorActionPreference = 'Stop'
[Console]::OutputEncoding = [Text.UTF8Encoding]::new($false)

$executables = @($Applications -split '\s+' | ForEach-Object { "bin\$_.exe" })
$executables += 'libexec\libredwg\dwg2dxf.exe'
foreach ($executable in $executables) {
    $destination = Join-Path $InstallDir $executable
    if (-not [IO.File]::Exists($destination)) { continue }

    # Test write access without modifying the file or interfering with readers.
    try {
        $stream = [IO.File]::Open($destination, [IO.FileMode]::Open, [IO.FileAccess]::Write,
                                  ([IO.FileShare]::ReadWrite -bor [IO.FileShare]::Delete))
        $stream.Dispose()
    } catch [IO.FileNotFoundException], [IO.DirectoryNotFoundException] {
        continue
    } catch [IO.IOException] {
        $errorCode = $_.Exception.GetBaseException().HResult
        if ($errorCode -notin 0x80070020, 0x80070021) { throw }

        if (-not $AllowAlternate) {
            throw "Installation destination is in use: $destination"
        }
        $suffix = [Guid]::NewGuid().ToString('N')
        $alternate = Join-Path $InstallDir "windows-local-$($Configuration.ToLowerInvariant())-$suffix"
        [Console]::Error.WriteLine("[WARN] Install file in use: $destination")
        Write-Output $alternate
        return
    }
}

Write-Output $InstallDir
