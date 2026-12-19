# Windows x64. Keep portable tools outside the project and verify each download.
$ErrorActionPreference = 'Stop'
Set-Location -LiteralPath $PSScriptRoot
$cache = Join-Path $env:LOCALAPPDATA 'RetroSnakeTools'
New-Item -ItemType Directory -Force -Path $cache | Out-Null

function Get-VerifiedDownload($url, $file, $sha256) {
    Write-Host "Downloading $url"
    & curl.exe -fSL --retry 2 -o "$file.part" $url
    if ($LASTEXITCODE -ne 0) { throw "Download failed. Check your connection or install Node.js and Zig in PATH." }
    if ((Get-FileHash -LiteralPath "$file.part" -Algorithm SHA256).Hash -ne $sha256) {
        throw "SHA-256 mismatch for $url"
    }
    Move-Item -LiteralPath "$file.part" -Destination $file -Force
}

$node = (Get-Command node.exe -CommandType Application -ErrorAction SilentlyContinue | Select-Object -First 1).Source
if (!$node) {
    $node = "$cache\node-v22.24.0.exe"
    if (!(Test-Path -LiteralPath $node)) {
        Get-VerifiedDownload 'https://nodejs.org/dist/v22.24.0/win-x64/node.exe' $node 'f691be7921d1e32d13307f3ed4ef16958d2ea36b69586c5a51043cbd220ca825'
    }
}
$zig = (Get-Command zig.exe -CommandType Application -ErrorAction SilentlyContinue | Select-Object -First 1).Source
if (!$zig) {
    $zig = "$cache\zig-windows-x86_64-0.13.0\zig.exe"
    if (!(Test-Path -LiteralPath $zig)) {
        Get-VerifiedDownload 'https://ziglang.org/download/0.13.0/zig-windows-x86_64-0.13.0.zip' "$cache\zig.zip" 'd859994725ef9402381e557c60bb57497215682e355204d754ee3df75ee3c158'
        Write-Host 'Extracting Zig...'
        & tar.exe -xf "$cache\zig.zip" -C $cache
        if ($LASTEXITCODE -ne 0) { throw 'Cannot extract Zig.' }
    }
}
& $node build-web.js $zig
exit $LASTEXITCODE
