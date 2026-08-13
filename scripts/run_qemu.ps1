# run_qemu.ps1
# Launches QEMU with the speaking clock firmware and pipes
# console output through the Python TTS bridge.
#
# Usage:
#   cd C:\Users\india\speaking_clock
#   .\scripts\run_qemu.ps1

$QEMU    = "C:\Users\india\qemu\qemu-system-arm.exe"
$ELF     = "build\speaking_clock.elf"
$BRIDGE  = "scripts\tts_bridge.py"
$PYTHON  = "python"

# Check firmware exists
if (-not (Test-Path $ELF)) {
    Write-Host "ERROR: Firmware not found at $ELF" -ForegroundColor Red
    Write-Host "Run 'make' first to build the project." -ForegroundColor Yellow
    exit 1
}

Write-Host "======================================" -ForegroundColor Cyan
Write-Host " Speaking Clock — QEMU + TTS Bridge  " -ForegroundColor Cyan
Write-Host "======================================" -ForegroundColor Cyan
Write-Host ""
Write-Host "QEMU machine : mps2-an385 (Cortex-M3)"
Write-Host "Firmware     : $ELF"
Write-Host "TTS bridge   : $BRIDGE"
Write-Host ""
Write-Host "Controls:"
Write-Host "  Press 't' in the QEMU window to announce the time"
Write-Host "  Press Ctrl+A then X  to exit QEMU"
Write-Host ""

# Launch QEMU and pipe its stdout to the Python TTS bridge
& $QEMU `
    -machine mps2-an385 `
    -cpu cortex-m3 `
    -kernel $ELF `
    -nographic `
    -serial mon:stdio `
    -netdev user,id=net0 `
    -net nic,model=lan9118,netdev=net0 | & $PYTHON $BRIDGE
