param([int]$IntervalSeconds = 1)
$ErrorActionPreference = 'Continue'
Write-Host "Monitoring all audiodg.exe processes for MicBridgeAPO.dll."
Write-Host "Keep this window running while Test-CapturePackets.exe is active."
Write-Host "Stop with Ctrl+C."
while ($true) {
    $processes = @(Get-Process -Name audiodg -ErrorAction SilentlyContinue)
    $timestamp = Get-Date -Format 'yyyy-MM-dd HH:mm:ss.fff'
    if ($processes.Count -eq 0) { Write-Host "[$timestamp] No audiodg.exe process found." }
    foreach ($process in $processes) {
        $processId = $process.Id
        try {
            $modules = @($process.Modules)
            $match = $modules | Where-Object { $_.ModuleName -ieq 'MicBridgeAPO.dll' }
            if ($match) {
                foreach ($module in $match) { Write-Host "[$timestamp] PID=$processId DLL=LOADED Path=$($module.FileName)" }
            } else {
                Write-Host "[$timestamp] PID=$processId DLL=NOT_FOUND" }
        } catch {
            Write-Host "[$timestamp] PID=$processId INSPECTION_ERROR=$($_.Exception.Message)"
        }
    }
    Start-Sleep -Seconds $IntervalSeconds
}
