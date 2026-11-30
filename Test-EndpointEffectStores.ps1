$ErrorActionPreference = 'Stop'

$endpointGuid = '{cf9ccd95-754b-4c27-a433-54265883928a}'
$endpointRoot = "HKLM:\SOFTWARE\Microsoft\Windows\CurrentVersion\MMDevices\Audio\Capture\$endpointGuid"
$deviceInstance = 'USB\VID_0909&PID_0058&MI_00\9&B352806&0&0000'
$deviceRoot = "HKLM:\SYSTEM\CurrentControlSet\Enum\$deviceInstance"

function Show-RegistryTree {
    param([string]$Path, [string]$Label)

    Write-Output ""
    Write-Output "===== $Label ====="
    Write-Output "Path: $Path"

    if (-not (Test-Path -LiteralPath $Path)) {
        Write-Output 'NOT FOUND'
        return
    }

    $keys = @((Get-Item -LiteralPath $Path)) + @(Get-ChildItem -LiteralPath $Path -Recurse -ErrorAction SilentlyContinue)
    foreach ($key in $keys) {
        $relative = $key.Name
        Write-Output ""
        Write-Output "[$relative]"
        $item = Get-Item -LiteralPath $key.PSPath
        foreach ($valueName in $item.GetValueNames()) {
            $value = $item.GetValue($valueName, $null, 'DoNotExpandEnvironmentNames')
            if ($value -is [byte[]]) {
                $display = '[REG_BINARY length={0}]' -f $value.Length
            } elseif ($value -is [string[]]) {
                $display = $value -join ' ; '
            } elseif ($null -eq $value) {
                $display = '<null>'
            } else {
                $display = [string]$value
            }
            Write-Output ("  {0} = {1}" -f $(if ($valueName) { $valueName } else { '(Default)' }), $display)
        }
    }
}

Write-Output 'MicBridge endpoint property-store diagnostic'
Write-Output 'READ-ONLY: does not change Registry or audio settings.'
Write-Output "Endpoint: $endpointGuid"
Show-RegistryTree -Path $endpointRoot -Label 'CAPTURE ENDPOINT PROPERTIES (Properties and FxProperties)'
Show-RegistryTree -Path "$deviceRoot\Device Parameters" -Label 'USB DEVICE PARAMETERS'
Show-RegistryTree -Path $deviceRoot -Label 'USB DEVICE ENUM REGISTRATION'

Write-Output ""
Write-Output '===== TARGET PROPERTY IDS ====='
Write-Output 'PKEY_FX_EndpointEffectClsid: {D04E05A6-594B-4FB6-A80D-01AF5EED7D1D},7'
Write-Output 'PKEY_CompositeFX_EndpointEffectClsid: {D04E05A6-594B-4FB6-A80D-01AF5EED7D1D},15'
Write-Output 'PKEY_FX_Association: {D04E05A6-594B-4FB6-A80D-01AF5EED7D1D},0'
Write-Output 'Compare these keys in the endpoint FxProperties store; this report also prints other registered values that may affect selection.'
Write-Output '===== COMPLETE ====='
