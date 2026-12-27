param([switch]$Clean, [switch]$Run)
$ErrorActionPreference = 'Stop'
$simDir = $PSScriptRoot
$root = Split-Path $simDir -Parent
$buildDir = Join-Path $root 'build\simulator'

$cmake = 'C:\Espressif\tools\cmake\4.0.3\bin\cmake.exe'
$ninja = 'C:\Espressif\tools\ninja\1.12.1'
$sdl2 = 'C:\Tools\SDL2\SDL2-2.32.10\x86_64-w64-mingw32'

$mingw = Get-ChildItem "$env:LOCALAPPDATA\Microsoft\WinGet\Packages" -Directory -Filter 'BrechtSanders.WinLibs.POSIX.UCRT*' |
    ForEach-Object { Join-Path $_.FullName 'mingw64\bin' } |
    Where-Object { Test-Path (Join-Path $_ 'gcc.exe') } |
    Select-Object -First 1
if (-not $mingw) { throw 'MinGW gcc not found. Install with: winget install --id BrechtSanders.WinLibs.POSIX.UCRT' }
if (-not (Test-Path "$sdl2\lib\cmake\SDL2\sdl2-config.cmake")) { throw "SDL2 not found at $sdl2" }

$oldPath = $env:Path
$oldTemp,$oldTmp,$oldDir = $env:TEMP,$env:TMP,$env:TMPDIR
try {
  $tempPath = Join-Path $root 'build\tmp'
  New-Item -ItemType Directory -Force $tempPath | Out-Null
  $env:TEMP = $env:TMP = $env:TMPDIR = $tempPath
  $env:Path = "$mingw;$ninja;$oldPath"

  $opt = @()
  if ($Clean) { $opt += '--fresh' }
  & $cmake -S $simDir -B $buildDir -G Ninja `
      "-DCMAKE_BUILD_TYPE=Debug" `
      "-DCMAKE_C_COMPILER=$mingw\gcc.exe" `
      "-DCMAKE_CXX_COMPILER=$mingw\g++.exe" `
      "-DCMAKE_PREFIX_PATH=$sdl2" `
      "-DSDL2_DIR=$sdl2\lib\cmake\SDL2" @opt
  if ($LASTEXITCODE) { throw "CMake configure failed ($LASTEXITCODE)" }

  & $cmake --build $buildDir --parallel 8
  if ($LASTEXITCODE) { throw 'Build failed' }

  Write-Host "Simulator built: $(Join-Path $buildDir 'lvgl_simulator.exe')"
  if ($Run) {
    & (Join-Path $buildDir 'lvgl_simulator.exe')
  }
} finally {
  $env:TEMP,$env:TMP,$env:TMPDIR = $oldTemp,$oldTmp,$oldDir
  $env:Path = $oldPath
}
