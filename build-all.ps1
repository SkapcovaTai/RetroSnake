# Compile Web first. This also generates program.h and sets up Node and Zig.
$ErrorActionPreference = 'Stop'
. "$PSScriptRoot\build-web.ps1"

function Expand-SelectedFiles($archive, $directory, $entries) {
    & tar.exe -xf $archive -C $directory @entries
    if ($LASTEXITCODE -ne 0) { throw "Cannot unpack $archive" }
}

# SDL2 for both Windows targets. The game itself is compiled below.
$win = "$cache/SDL2-2.30.9"
if (!(Test-Path -LiteralPath "$win/.ready")) {
    $archive = "$cache/SDL2-2.30.9.tar.gz"
    Get-VerifiedDownload 'https://www.libsdl.org/release/SDL2-devel-2.30.9-mingw.tar.gz' $archive 'b188d165dc4a0372042bff3d0c18e9bb90772581e92a7b8b47b521b47714f75c'
    Expand-SelectedFiles $archive $cache @('SDL2-2.30.9')
    Set-Content -LiteralPath "$win/.ready" -Value 'ok'
}
foreach ($arch in 'x86_64','x86') {
    Write-Host "Compiling Windows $arch"
    $prefix = if ($arch -eq 'x86') { 'i686' } else { 'x86_64' }
    $sdl = "$win/$prefix-w64-mingw32"
    $out = "build/windows-$arch"
    New-Item -ItemType Directory -Force -Path $out | Out-Null
    & $zig cc -target "$arch-windows-gnu" -std=c99 -O2 -s main.c "-I$sdl/include/SDL2" "$sdl/lib/libSDL2.dll.a" -o "$out/RetroSnake.exe"
    if ($LASTEXITCODE -ne 0) { throw "Windows $arch build failed." }
    Copy-Item -LiteralPath "$sdl/bin/SDL2.dll" -Destination $out -Force
    Copy-Item -LiteralPath "$win/LICENSE.txt" -Destination "$out/SDL2-LICENSE.txt" -Force
}

# Extract only the required Debian headers and shared library. No WSL needed.
$linux = "$cache/SDL2-debian-2.26.5"
$lib = 'usr/lib/x86_64-linux-gnu/libSDL2-2.0.so.0.2600.5'
function Get-DebianSDL($package, $hash, $entries) {
    $url = "https://deb.debian.org/debian/pool/main/libs/libsdl2/${package}_2.26.5+dfsg-1_amd64.deb"
    Get-VerifiedDownload $url "$linux/$package.deb" $hash
    Expand-SelectedFiles "$linux/$package.deb" $linux @('data.tar.xz')
    Expand-SelectedFiles "$linux/data.tar.xz" $linux $entries
}
if (!(Test-Path -LiteralPath "$linux/.ready")) {
    New-Item -ItemType Directory -Force -Path $linux | Out-Null
    Get-DebianSDL 'libsdl2-dev' 'c5f5d683f8a1c0772e75e82c0696e03476ddbb012ee0fc592d8472ebee524940' @('./usr/include/SDL2','./usr/include/x86_64-linux-gnu/SDL2/_real_SDL_config.h')
    Get-DebianSDL 'libsdl2-2.0-0' '9f97f2ccf78573d5327ba34c9553952520f9d4da5af2b390d919eabdac69c546' @("./$lib")
    Set-Content -LiteralPath "$linux/.ready" -Value 'ok'
}
Write-Host 'Compiling Linux x86_64'
& $zig cc -target x86_64-linux-gnu.2.31 -std=c99 -O2 -s main.c "-I$linux/usr/include/SDL2" "-I$linux/usr/include/x86_64-linux-gnu" "$linux/$lib" -o build/retro-snake-linux
if ($LASTEXITCODE -ne 0) { throw 'Linux build failed.' }
Write-Host "All four builds completed in $PSScriptRoot\build"
