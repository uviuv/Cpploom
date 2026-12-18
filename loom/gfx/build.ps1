# Build the Loom GFX engine as a static library local to the engine folder, then link the example.
#   ./build.ps1   -> build/libgfx.a  and  build/gfx_example.exe        (build/ is gitignored)
$ErrorActionPreference = 'Stop'
Set-Location $PSScriptRoot

$cxx = if ($env:CXX) { $env:CXX } else { 'g++' }
$ar = if ($env:AR) { $env:AR } else { 'ar' }
$out = 'build'
$obj = "$out/obj"
New-Item -ItemType Directory -Force $obj | Out-Null

$engine = @('context.cpp', 'geometry.cpp', 'texture.cpp', 'environment.cpp', 'renderer.cpp')
$objs = @()
foreach ($src in $engine) {
  $o = Join-Path $obj ($src -replace '\.cpp$', '.o')
  & $cxx -std=c++17 -O2 -Wall -Wextra -c $src -o $o
  if ($LASTEXITCODE -ne 0) { throw "compile failed: $src" }
  $objs += $o
}
Remove-Item -Force "$out/libgfx.a" -ErrorAction SilentlyContinue
& $ar rcs "$out/libgfx.a" @objs
if ($LASTEXITCODE -ne 0) { throw "archive failed" }
Write-Host "built gfx/$out/libgfx.a"

& $cxx -std=c++17 -O2 -Wall -Wextra example.cpp "$out/libgfx.a" -lopengl32 -lgdi32 -luser32 -o "$out/gfx_example.exe"
if ($LASTEXITCODE -ne 0) { throw "example link failed" }
Write-Host "built gfx/$out/gfx_example.exe"
