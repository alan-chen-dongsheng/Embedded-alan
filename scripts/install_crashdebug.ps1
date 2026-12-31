# Use the upstream Windows binary and its companion runtime, pinned together.
$ErrorActionPreference = 'Stop'
$rev = 'ae191d7ad96258570d5e6685619cab31c0d3859c'
$dest = 'C:\STM32\CrashDebug\ae191d7'
$files = @{
    'CrashDebug.exe' = '8B783F100B244DF8FBDF507E0709482A172E6171A84D4028762011E034EEDDA4'
    'libgcc_s_dw2-1.dll' = '2CE9908EDFE339F039C873BDA899C8DB0975AB5D980A11D6BBB43ECCB5246EC7'
}
New-Item -ItemType Directory -Force $dest | Out-Null
$url = "https://raw.githubusercontent.com/adamgreen/CrashDebug/$rev"
foreach ($file in $files.Keys) {
    $path = Join-Path $dest $file
    if ((Test-Path $path) -and (Get-FileHash $path).Hash -eq $files[$file]) { continue }
    Invoke-WebRequest "$url/bins/win32/$file" -OutFile "$path.tmp" -UseBasicParsing
    if ((Get-FileHash "$path.tmp").Hash -ne $files[$file]) { throw "Hash mismatch: $file" }
    Move-Item -LiteralPath "$path.tmp" -Destination $path -Force
}
if (!(Test-Path "$dest\LICENSE")) {
    Invoke-WebRequest "$url/LICENSE" -OutFile "$dest\LICENSE" -UseBasicParsing
}
