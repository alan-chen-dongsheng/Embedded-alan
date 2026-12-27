param(
  [Parameter(Position = 0)]
  [ValidateSet('firmware', 'simulator', 'all')]
  [string]$Target = 'firmware',
  [ValidateSet('Debug', 'Release')]
  [string]$Config = 'Debug',
  [switch]$Clean,
  [switch]$Run,
  [Alias('h')]
  [switch]$Help,
  [int]$Jobs = 8
)
$ErrorActionPreference = 'Stop'

if ($Help) {
  Write-Host @"
Usage: .\scripts\build.ps1 [Target] [options]

Target (positional, default: firmware):
  firmware              Build STM32 firmware
  simulator             Build PC LVGL simulator
  all                   Build firmware and simulator

Options:
  -h, -Help             Show this help
  -Config <type>        Debug or Release (default: Debug)
  -Clean                Fresh configure and clean rebuild
  -Run                  Run simulator after build (simulator/all only)
  -Jobs <n>             Parallel build jobs (default: 8)

Examples:
  .\scripts\build.ps1 firmware
  .\scripts\build.ps1 simulator -Clean
  .\scripts\build.ps1 all -Config Release
  .\scripts\build.ps1 simulator -Run
"@
  exit 0
}

$root = Split-Path $PSScriptRoot -Parent
$gcc = 'C:\STM32\bundles\gnu-tools-for-stm32\15.3.1+st.1\bin'
$cmake = 'C:\Espressif\tools\cmake\4.0.3\bin\cmake.exe'
$ninja = 'C:\Espressif\tools\ninja\1.12.1'
$sdl2 = 'C:\Tools\SDL2\SDL2-2.32.10\x86_64-w64-mingw32'

function Get-MingwBin {
  $packages = Join-Path $env:LOCALAPPDATA 'Microsoft\WinGet\Packages'
  if (-not (Test-Path $packages)) { return $null }
  return Get-ChildItem $packages -Directory -Filter 'BrechtSanders.WinLibs.POSIX.UCRT*' |
    ForEach-Object { Join-Path $_.FullName 'mingw64\bin' } |
    Where-Object { Test-Path (Join-Path $_ 'gcc.exe') } |
    Select-Object -First 1
}

function Invoke-FirmwareBuild {
  Push-Location $root
  try {
    $cmakeArgs = @('--preset', $Config)
    if ($Clean) { $cmakeArgs += '--fresh' }
    & $cmake @cmakeArgs
    if ($LASTEXITCODE) { throw "Firmware CMake configure failed ($LASTEXITCODE)" }

    $cmakeArgs = @('--build', '--preset', $Config, '--parallel', "$Jobs")
    if ($Clean) { $cmakeArgs += '--clean-first' }
    & $cmake @cmakeArgs
    if ($LASTEXITCODE) { throw "Firmware build failed ($LASTEXITCODE)" }

    $elf = Join-Path $root "build\$Config\alan-stm32.elf"
    Write-Host "Firmware built: $elf"
  } finally {
    Pop-Location
  }
}

function Invoke-SimulatorBuild {
  param([string]$Mingw)

  $simDir = Join-Path $root 'Simulator'
  $buildDir = Join-Path $root 'build\simulator'
  if (-not $Mingw) { throw 'MinGW gcc not found. Install with: winget install --id BrechtSanders.WinLibs.POSIX.UCRT' }
  if (-not (Test-Path "$sdl2\lib\cmake\SDL2\sdl2-config.cmake")) { throw "SDL2 not found at $sdl2" }

  $cmakeArgs = @(
    '-S', $simDir,
    '-B', $buildDir,
    '-G', 'Ninja',
    "-DCMAKE_BUILD_TYPE=$Config",
    "-DCMAKE_C_COMPILER=$Mingw\gcc.exe",
    "-DCMAKE_CXX_COMPILER=$Mingw\g++.exe",
    "-DCMAKE_PREFIX_PATH=$sdl2",
    "-DSDL2_DIR=$sdl2\lib\cmake\SDL2"
  )
  if ($Clean) { $cmakeArgs += '--fresh' }
  & $cmake @cmakeArgs
  if ($LASTEXITCODE) { throw "Simulator CMake configure failed ($LASTEXITCODE)" }

  & $cmake --build $buildDir --parallel $Jobs
  if ($LASTEXITCODE) { throw "Simulator build failed ($LASTEXITCODE)" }

  Write-Host "Simulator built: $(Join-Path $buildDir 'lvgl_simulator.exe')"
}

if ($Run -and $Target -eq 'firmware') {
  throw '-Run is only valid for simulator or all'
}

$buildFirmware = $Target -in @('firmware', 'all')
$buildSimulator = $Target -in @('simulator', 'all')

$mingw = $null
if ($buildSimulator) { $mingw = Get-MingwBin }

$oldPath = $env:Path
$oldTemp, $oldTmp, $oldDir = $env:TEMP, $env:TMP, $env:TMPDIR
try {
  $tempPath = Join-Path $root 'build\tmp'
  New-Item -ItemType Directory -Force $tempPath | Out-Null
  $env:TEMP = $env:TMP = $env:TMPDIR = $tempPath

  $pathPrefix = @()
  if ($buildFirmware) { $pathPrefix += $gcc }
  if ($buildSimulator) { $pathPrefix += $mingw }
  $pathPrefix += $ninja
  $env:Path = (($pathPrefix -join ';') + ';' + $oldPath)

  if ($buildFirmware) { Invoke-FirmwareBuild }
  if ($buildSimulator) { Invoke-SimulatorBuild -Mingw $mingw }

  if ($Run) {
    $exe = Join-Path $root 'build\simulator\lvgl_simulator.exe'
    if (-not (Test-Path $exe)) { throw "Simulator executable not found at $exe" }
    & $exe
  }
} finally {
  $env:TEMP, $env:TMP, $env:TMPDIR = $oldTemp, $oldTmp, $oldDir
  $env:Path = $oldPath
}
