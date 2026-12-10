param(
    [string]$Port = 'COM3',
    [switch]$Monitor
)

$ErrorActionPreference = 'Stop'

function Find-IdfProfile {
    $candidates = @()
    if ($env:IDF_PWSH_PROFILE) {
        $candidates += $env:IDF_PWSH_PROFILE
    }
    if ($env:IDF_TOOLS_PATH -and (Test-Path -LiteralPath $env:IDF_TOOLS_PATH)) {
        $candidates += Get-ChildItem -LiteralPath $env:IDF_TOOLS_PATH -Filter 'Microsoft.*.PowerShell_profile.ps1' -File -ErrorAction SilentlyContinue | Sort-Object Name | Select-Object -ExpandProperty FullName
    }
    $candidates += 'D:\Tool\Installed\Espressif\tools\Microsoft.v5.5.6.PowerShell_profile.ps1'
    return ($candidates | Where-Object { Test-Path -LiteralPath $_ } | Select-Object -First 1)
}

if (-not (Get-Command idf.py -ErrorAction SilentlyContinue)) {
    $profile = Find-IdfProfile
    if (-not $profile) {
        throw 'ESP-IDF environment is not loaded. Open IDF_v5.5.6_Powershell or install ESP-IDF first.'
    }
    . $profile
}

$projectDir = (Resolve-Path (Join-Path $PSScriptRoot '..\Project\ESP-IDF')).Path
Push-Location $projectDir
try {
    & idf.py -p $Port flash
    if ($LASTEXITCODE -ne 0) {
        exit $LASTEXITCODE
    }

    if ($Monitor) {
        & idf.py -p $Port monitor
        if ($LASTEXITCODE -ne 0) {
            exit $LASTEXITCODE
        }
    }
}
finally {
    Pop-Location
}
