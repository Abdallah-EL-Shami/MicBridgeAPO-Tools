[CmdletBinding()]
param(
    [string]$DllPath = "$env:ProgramFiles\MicBridgeAPO\MicBridgeAPO.dll"
)

$targetName = [System.IO.Path]::GetFileName($DllPath)
$processes = @(Get-Process -Name audiodg -ErrorAction SilentlyContinue)

if (-not $processes) {
    Write-Output "No audiodg.exe process was found."
    exit 0
}

$results = foreach ($process in $processes) {
    $loaded = $false
    $matchedPath = $null
    $moduleError = $null
    try {
        foreach ($module in $process.Modules) {
            if ($module.ModuleName -ieq $targetName) {
                $loaded = $true
                $matchedPath = $module.FileName
                break
            }
        }
    }
    catch {
        $moduleError = $_.Exception.Message
    }

    [pscustomobject]@{
        ProcessId   = $process.Id
        StartTime   = $process.StartTime
        DLLLoaded   = $loaded
        DLLPath     = $matchedPath
        ModuleError = $moduleError
    }
}
$results | Format-List
