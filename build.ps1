[CmdletBinding()]
param(
    [string] $Configuration = 'Release',
    [string] $BuildDirectory = 'build/bootstrap-vs2022-win32'
)

$ErrorActionPreference = 'Stop'
$sourceDirectory = $PSScriptRoot
$buildPath = Join-Path $sourceDirectory $BuildDirectory

$cmakeCommand = Get-Command cmake -ErrorAction SilentlyContinue
if ($cmakeCommand) {
    $cmake = $cmakeCommand.Source
} else {
    $cmake = 'C:\Program Files\Microsoft Visual Studio\18\Community\Common7\IDE\CommonExtensions\Microsoft\CMake\CMake\bin\cmake.exe'
    if (-not (Test-Path -LiteralPath $cmake -PathType Leaf)) {
        throw 'CMake was not found. Install CMake or Visual Studio C++ tools.'
    }
}

& $cmake -S $sourceDirectory -B $buildPath -G 'Visual Studio 17 2022' -A Win32
if ($LASTEXITCODE -ne 0) { throw "CMake configure failed with exit code $LASTEXITCODE." }

# MSBuild's file tracker records no reads below LocalApplicationData,
# ProgramData or the temporary directory. In a source tree there (a scratch
# worktree), a changed header would not rebuild the files that include it,
# and objects with old structure layouts would link into the game. There,
# a header newer than the last build discards the compiled objects.
$sourceFull = [System.IO.Path]::GetFullPath($sourceDirectory)
$untrackedRoots = @(
    [System.Environment]::GetFolderPath('LocalApplicationData'),
    [System.Environment]::GetFolderPath('CommonApplicationData'),
    [System.IO.Path]::GetTempPath()
) | Where-Object { $_ -and $sourceFull.StartsWith([System.IO.Path]::GetFullPath($_), [System.StringComparison]::OrdinalIgnoreCase) }
$headerStamp = Join-Path $buildPath 'headers.stamp'
if ($untrackedRoots) {
    $newestHeader = Get-ChildItem -LiteralPath (Join-Path $sourceDirectory 'game'), (Join-Path $sourceDirectory 'tests') -Recurse -File -Filter '*.h' -ErrorAction SilentlyContinue |
        Sort-Object LastWriteTimeUtc -Descending | Select-Object -First 1
    if ($newestHeader -and (-not (Test-Path -LiteralPath $headerStamp) -or
        $newestHeader.LastWriteTimeUtc -gt (Get-Item -LiteralPath $headerStamp).LastWriteTimeUtc)) {
        Get-ChildItem -LiteralPath $buildPath -Directory -Filter '*.dir' |
            ForEach-Object { Join-Path $_.FullName $Configuration } |
            Where-Object { Test-Path -LiteralPath $_ } |
            ForEach-Object { Remove-Item -LiteralPath $_ -Recurse -Force }
    }
}

& $cmake --build $buildPath --config $Configuration --target pharaoh_clean_bootstrap -- /m
if ($LASTEXITCODE -ne 0) { throw "Bootstrap build failed with exit code $LASTEXITCODE." }
if ($untrackedRoots) { Set-Content -LiteralPath $headerStamp -Value (Get-Date -Format o) -Encoding ascii }

$executable = Join-Path $buildPath "$Configuration/LostTomb.exe"
if (-not (Test-Path -LiteralPath $executable -PathType Leaf)) {
    throw "Build succeeded but expected executable is missing: $executable"
}

$file = Get-Item -LiteralPath $executable
$hash = (Get-FileHash -LiteralPath $executable -Algorithm SHA256).Hash.ToLowerInvariant()
Write-Output "Executable: $($file.FullName)"
Write-Output "Size: $($file.Length) bytes"
Write-Output "SHA-256: $hash"
Write-Output 'Launched: no'
