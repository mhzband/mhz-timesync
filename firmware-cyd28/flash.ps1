param(
    [Parameter(Position=0)][ValidatePattern('^COM[1-9][0-9]*$')][string]$Port,
    [ValidateSet(115200,460800,921600)][int]$Baud=460800,
    [switch]$CheckOnly
)
$ErrorActionPreference='Stop'
Push-Location $PSScriptRoot
try {
    $files = [ordered]@{'0x1000'='bootloader.bin';'0x8000'='partitions.bin';'0xe000'='boot_app0.bin';'0x10000'='firmware.bin'}
    $manifest = Get-Content bin/SHA256.txt
    $imageArgs = @()
    foreach ($address in $files.Keys) {
        $f = $files[$address]
        $hash = (Get-FileHash "bin/$f" -Algorithm SHA256).Hash
        if ($manifest -notcontains "$hash  $f") { throw "Bad SHA256 for $f. Run build.ps1 or extract the original ZIP." }
        Write-Host "$address  $f  OK"
        $imageArgs += @($address,"bin/$f")
    }
    if ($CheckOnly) { Write-Host 'File check passed. No device access.'; return }
    if (!$Port) { throw 'Specify the board port, e.g. .\flash.ps1 -Port COM11' }
    $core = $env:PLATFORMIO_CORE_DIR
    if (!$core) { $core = Join-Path $HOME '.platformio' }
    $py = Join-Path $core 'penv/Scripts/python.exe'
    $tool = Join-Path $core 'packages/tool-esptoolpy/esptool.py'
    $esp = Get-ChildItem "$env:LOCALAPPDATA\Arduino15\packages\esp32\tools\esptool_py\*\esptool.exe" -ErrorAction SilentlyContinue | Sort-Object LastWriteTime -Descending | Select-Object -First 1
    $prefix=@()
    if ((Test-Path $py) -and (Test-Path $tool)) { $exe=$py; $prefix=@($tool) }
    elseif ($esp) { $exe=$esp.FullName }
    elseif (Get-Command esptool -ErrorAction SilentlyContinue) { $exe='esptool' }
    else { throw 'Install ESP32 by Espressif in Arduino IDE or run build.ps1 first.' }
    Write-Host "ESP32-2432S028 / 4 MB / $Port / $Baud"
    & $exe @prefix --chip esp32 --port $Port --baud $Baud --before default_reset --after hard_reset write_flash -z @imageArgs
    if ($LASTEXITCODE -ne 0) { throw 'Flash failed. Close Serial Monitor and check port and BOOT mode.' }
    Write-Host 'Flash OK' -ForegroundColor Green
} finally { Pop-Location }
