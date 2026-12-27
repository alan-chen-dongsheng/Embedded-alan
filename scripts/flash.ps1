param(
  [ValidateSet('Debug', 'Release')]
  [string]$Config = 'Debug',
  [string]$File,
  [switch]$Build,
  [switch]$UnderReset,
  [switch]$Screenshot,
  [string]$ScreenshotFile,
  [int]$ScreenshotDelay = 2,
  [Alias('h')]
  [switch]$Help
)
$ErrorActionPreference = 'Stop'

if ($Help) {
  Write-Host @"
Usage: .\scripts\flash.ps1 [options]

Options:
  -h, -Help             Show this help
  -Config <type>        Debug or Release firmware to flash (default: Debug)
  -File <path>          Firmware image to flash (default: build\<Config>\alan-stm32.elf)
  -Build                Build firmware before flashing
  -UnderReset           Connect to target under reset (SWD mode=UR)
  -Screenshot           Capture a board screenshot after flashing
  -ScreenshotFile <path> Screenshot output path (default: build\screenshot.png)
  -ScreenshotDelay <sec> Delay before screenshot capture (default: 2)

Examples:
  .\scripts\flash.ps1
  .\scripts\flash.ps1 -Build
  .\scripts\flash.ps1 -Config Release
  .\scripts\flash.ps1 -File build\Debug\alan-stm32.elf
  .\scripts\flash.ps1 -Screenshot
"@
  exit 0
}

$root = Split-Path $PSScriptRoot -Parent
$programmer = 'C:\STM32\bundles\programmer\2.24.0+st.1\bin\STM32_Programmer_CLI.exe'

if ($Build) {
  $buildScript = Join-Path $PSScriptRoot 'build.ps1'
  & $buildScript firmware -Config $Config
  if ($LASTEXITCODE) { throw "Firmware build failed ($LASTEXITCODE)" }
}

if (-not (Test-Path $programmer)) {
  $cmd = Get-Command STM32_Programmer_CLI.exe -ErrorAction SilentlyContinue
  if ($cmd) {
    $programmer = $cmd.Source
  } else {
    throw "STM32_Programmer_CLI.exe not found at $programmer"
  }
}

$firmware = if ($File) { $File } else { Join-Path $root "build\$Config\alan-stm32.elf" }
if (-not (Test-Path $firmware)) {
  throw "Firmware not found at $firmware. Run .\scripts\build.ps1 firmware first or pass -Build."
}
$firmware = (Resolve-Path $firmware).Path

$connect = if ($UnderReset) { @('port=SWD', 'mode=UR') } else { @('port=SWD') }
$cliArgs = @('-c') + $connect + @('-w', $firmware)
if ([IO.Path]::GetExtension($firmware) -ieq '.bin') {
  $cliArgs += '0x08000000'
}
$cliArgs += @('-v', '-rst')

Write-Host "Programmer: $programmer"
Write-Host "Firmware:   $firmware"
& $programmer @cliArgs
if ($LASTEXITCODE) { throw "Flash failed ($LASTEXITCODE)" }
Write-Host "Flash complete and verified: $firmware"

if ($Screenshot) {
  $dumpScript = Join-Path $PSScriptRoot 'dump_screen.py'
  if (-not (Test-Path $dumpScript)) {
    throw "Screenshot script not found at $dumpScript"
  }
  $python = Get-Command python -ErrorAction SilentlyContinue
  if (-not $python) {
    throw "python not found; install Python 3 to capture screenshots"
  }
  if ($ScreenshotDelay -gt 0) {
    Start-Sleep -Seconds $ScreenshotDelay
  }
  $shotArgs = @($dumpScript)
  if ($ScreenshotFile) { $shotArgs += @('-o', $ScreenshotFile) }
  & $python.Source @shotArgs
  if ($LASTEXITCODE) { throw "Screenshot capture failed ($LASTEXITCODE)" }
}
