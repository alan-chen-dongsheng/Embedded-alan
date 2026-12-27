param([switch]$Clean)
$ErrorActionPreference = 'Stop'
$root = $PSScriptRoot
$gcc = 'C:\STM32\bundles\gnu-tools-for-stm32\15.3.1+st.1\bin'
$cmake = 'C:\Espressif\tools\cmake\4.0.3\bin\cmake.exe'
$old = $env:Path
$oldTemp,$oldTmp,$oldDir = $env:TEMP,$env:TMP,$env:TMPDIR
Push-Location $root
try {
  $tempPath = "$root\build\tmp"
  New-Item -ItemType Directory -Force $tempPath | Out-Null
  $env:TEMP = $env:TMP = $env:TMPDIR = $tempPath
  $env:Path = "$gcc;C:\Espressif\tools\ninja\1.12.1;$old"
  $opt = @()
  if ($Clean) { $opt += "--fresh" }
  & $cmake --preset Debug @opt
  if ($LASTEXITCODE) { throw "CMake configure failed ($LASTEXITCODE)" }
  $opt = @()
  if ($Clean) { $opt += "--clean-first" }
  & $cmake --build --preset Debug --parallel 8 @opt
  if ($LASTEXITCODE) { throw 'Build failed' }
} finally { Pop-Location; $env:TEMP,$env:TMP,$env:TMPDIR = $oldTemp,$oldTmp,$oldDir; $env:Path = $old }
