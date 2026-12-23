# Windows PowerShell 5.1 / PowerShell 7
$ErrorActionPreference = 'Stop'
Push-Location $PSScriptRoot
try {
    $core = $env:PLATFORMIO_CORE_DIR
    if (!$core) { $core = Join-Path $HOME '.platformio' }
    $pio = Join-Path $core 'penv/Scripts/platformio.exe'
    if (!(Test-Path $pio)) {
        $pio = (Get-Command platformio,pio -CommandType Application -ErrorAction SilentlyContinue | Select-Object -First 1).Source
    }
    if (!$pio) { throw 'Install PlatformIO IDE in VS Code, wait for Core installation, then retry.' }
    & $pio run -e cyd28
    if ($LASTEXITCODE -ne 0) { throw 'Build failed. Previous bin folder unchanged.' }
    $packages = $env:PLATFORMIO_PACKAGES_DIR
    if (!$packages) { $packages = Join-Path $core 'packages' }
    $boot = Join-Path $packages 'framework-arduinoespressif32/tools/partitions/boot_app0.bin'
    if (!(Test-Path $boot)) { throw 'Missing boot_app0.bin. Check PLATFORMIO_PACKAGES_DIR.' }
    New-Item -Path bin -ItemType Directory -Force | Out-Null
    Copy-Item $boot bin/boot_app0.bin -Force
    foreach ($f in 'bootloader.bin','partitions.bin','firmware.bin') {
        Copy-Item ".pio/build/cyd28/$f" "bin/$f" -Force
    }
    $hashes = foreach ($f in 'bootloader.bin','partitions.bin','boot_app0.bin','firmware.bin') {
        (Get-FileHash "bin/$f" -Algorithm SHA256).Hash + '  ' + $f
    }
    $hashes | Set-Content bin/SHA256.txt -Encoding ASCII
    Write-Host 'Build OK. Files exported to bin/' -ForegroundColor Green
} finally { Pop-Location }
