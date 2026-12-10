param(
    [string]$IdfPath = 'D:\Tool\Installed\Espressif\v5.5.6\esp-idf',
    [string]$ToolsPath = 'D:\Tool\Installed\Espressif\tools'
)

$ErrorActionPreference = 'Stop'

function New-VendorLink {
    param(
        [Parameter(Mandatory = $true)][string]$Name,
        [Parameter(Mandatory = $true)][string]$Target
    )

    if (-not (Test-Path -LiteralPath $Target)) {
        throw "Vendor path does not exist: $Target"
    }

    $link = Join-Path $PSScriptRoot $Name
    if (Test-Path -LiteralPath $link) {
        $item = Get-Item -LiteralPath $link -Force
        if ($null -eq $item.LinkType) {
            throw "Refusing to replace a real directory: $link"
        }
        Remove-Item -LiteralPath $link
    }

    New-Item -ItemType Junction -Path $link -Target $Target | Out-Null
    Write-Host "linked $link -> $Target"
}

New-VendorLink -Name 'esp-idf' -Target $IdfPath
New-VendorLink -Name 'tools' -Target $ToolsPath
