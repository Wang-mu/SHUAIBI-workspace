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

function Invoke-Phase {
    param(
        [Parameter(Mandatory = $true)]
        [string]$Name
    )

    $runner = Join-Path $PSScriptRoot 'build\run_phase.bat'
    & cmd.exe /c "`"$runner`" $Name"
    if ($LASTEXITCODE -ne 0) {
        throw "Build phase '$Name' failed with exit code $LASTEXITCODE."
    }
}

if (-not (Get-Command idf.py -ErrorAction SilentlyContinue)) {
    $profile = Find-IdfProfile
    if (-not $profile) {
        throw 'ESP-IDF environment is not loaded. Open IDF_v5.5.6_Powershell or install ESP-IDF first.'
    }
    . $profile
}

Invoke-Phase 'before_build'

$compileBat = Join-Path $PSScriptRoot 'build\compile.bat'
if (-not (Test-Path -LiteralPath $compileBat)) {
    throw "Compile entry not found: $compileBat"
}

& cmd.exe /c "`"$compileBat`""
if ($LASTEXITCODE -ne 0) {
    exit $LASTEXITCODE
}

Invoke-Phase 'after_build'
