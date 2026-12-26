<#
.SYNOPSIS
    Installs the built installer, starts the app, upgrades it and removes it.

.DESCRIPTION
    Meant for a throwaway machine such as the CI runner: it needs an elevated
    shell and it installs, then removes, Claude Switcher for all users.
#>
[CmdletBinding()]
param()

Set-StrictMode -Version Latest
$ErrorActionPreference = 'Stop'

$output = (Resolve-Path -LiteralPath (Join-Path $PSScriptRoot '..\installer\Output')).Path
$setup = Get-ChildItem -LiteralPath $output -Filter '*-Setup.exe' | Sort-Object LastWriteTime -Descending | Select-Object -First 1
if (-not $setup) {
    throw "No installer was found in $output."
}
$installDirectory = Join-Path $env:ProgramFiles 'Claude Switcher'
if (Test-Path -LiteralPath $installDirectory) {
    throw "Claude Switcher is already installed in $installDirectory. This test would remove it."
}
$executable = Join-Path $installDirectory 'ClaudeSwitcher.exe'
$shortcut = Join-Path $env:ProgramData 'Microsoft\Windows\Start Menu\Programs\Claude Switcher.lnk'

function Invoke-Silently([string] $Path) {
    $process = Start-Process -FilePath $Path -ArgumentList '/VERYSILENT', '/SUPPRESSMSGBOXES', '/NORESTART' -PassThru -Wait
    if ($process.ExitCode -ne 0) {
        throw "$Path failed with exit code $($process.ExitCode)."
    }
}

function Start-InstalledApp {
    $app = Start-Process -FilePath $executable -PassThru
    $deadline = (Get-Date).AddSeconds(60)
    do {
        Start-Sleep -Seconds 1
        $app.Refresh()
        if ($app.HasExited) {
            throw "The installed app exited at startup with code $($app.ExitCode)."
        }
    } until ($app.MainWindowHandle -ne 0 -or (Get-Date) -gt $deadline)
    if ($app.MainWindowHandle -eq 0) {
        throw 'The installed app showed no window within 60 seconds.'
    }
    Start-Sleep -Seconds 5
    $app.Refresh()
    if ($app.HasExited) {
        throw "The installed app crashed after opening, with code $($app.ExitCode)."
    }
    return $app
}

Invoke-Silently $setup.FullName
foreach ($path in $executable, $shortcut, (Join-Path $installDirectory 'licenses\third-party')) {
    if (-not (Test-Path -LiteralPath $path)) {
        throw "The installer did not create $path."
    }
}
$app = Start-InstalledApp
Write-Host "Installed and started: window '$($app.MainWindowTitle)'." -ForegroundColor Green

Invoke-Silently $setup.FullName
if (-not $app.HasExited) {
    throw 'Reinstalling did not close the running app.'
}
$null = Start-InstalledApp
Write-Host 'Reinstalled over the running app and started again.' -ForegroundColor Green

Invoke-Silently (Join-Path $installDirectory 'unins000.exe')
# The uninstaller hands over to a copy of itself, so its files go a moment later.
$deadline = (Get-Date).AddSeconds(30)
while ((Test-Path -LiteralPath $installDirectory) -and (Get-Date) -lt $deadline) {
    Start-Sleep -Seconds 1
}
foreach ($path in $installDirectory, $shortcut) {
    if (Test-Path -LiteralPath $path) {
        throw "The uninstaller left $path behind."
    }
}
Write-Host 'Uninstalled cleanly.' -ForegroundColor Green
