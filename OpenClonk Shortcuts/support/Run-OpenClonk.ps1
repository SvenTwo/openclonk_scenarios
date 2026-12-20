[CmdletBinding()]
param(
    [Parameter(Mandatory)]
    [ValidateSet('RebuildLocal','RebuildWeb','UploadWeb','UploadScenarios')]
    [string]$Action,
    [switch]$Check
)

$ErrorActionPreference = 'Stop'
$scenarios = (Resolve-Path (Join-Path $PSScriptRoot '../..')).ProviderPath
$engine = Join-Path (Split-Path -Parent $scenarios) 'openclonk'
$localAppData = [Environment]::GetFolderPath('LocalApplicationData')
$builds = Join-Path $localAppData 'OpenClonkBuild'
$bin = Join-Path $builds 'msys64/ucrt64/bin'
$cmake = Join-Path $bin 'cmake.exe'
$native = Join-Path $builds 'build-x64'
$web = Join-Path $builds 'wasm-4.0.23'
$c4group = Join-Path $builds 'web-native-tools/c4group.exe'
$stage = Join-Path $builds 'shortcut-web'
$latest = Join-Path $stage 'latest.txt'
$installed = Join-Path $localAppData 'Programs/OpenClonk-SvenTwo'
$publish = Join-Path $engine 'tools/web/sync-tonky.ps1'
$env:Path = "$bin;$env:Path"

function Invoke-Checked([string]$Command, [string[]]$Arguments) {
    & $Command @Arguments
    if ($LASTEXITCODE -ne 0) { throw "$Command exited with code $LASTEXITCODE." }
}

function Get-NativeBuildFile([string]$Name) {
    if ($Name -eq 'SDL3.dll') { return (Join-Path $bin $Name) }
    return (Join-Path $native $Name)
}
function Get-StagedBuild {
    if (Test-Path -LiteralPath $latest -PathType Leaf) {
        $name = (Get-Content -LiteralPath $latest -Raw).Trim()
        if ($name -notmatch '^release-[a-f0-9]{32}$') { throw "Invalid staged release in $latest." }
        $directory = Join-Path $stage $name
        if (!(Test-Path -LiteralPath (Join-Path $directory 'web/asset-manifest.json'))) {
            throw "Missing staged release in $directory."
        }
        return $directory
    }
}

function New-StagedBuild([string]$Base) {
    $name = 'release-' + [guid]::NewGuid().ToString('N')
    $directory = Join-Path $stage $name
    $python = (Get-Command python.exe -ErrorAction Stop).Source
    Invoke-Checked $python @('-B', (Join-Path $PSScriptRoot 'stage_scenarios.py'),
        $engine, $scenarios, $c4group, (Join-Path $Base 'web'), (Join-Path $directory 'web')) | Out-Host
    $pointer = Join-Path $stage "$name.txt"
    Set-Content -LiteralPath $pointer -Value $name -Encoding ASCII
    Move-Item -LiteralPath $pointer -Destination $latest -Force
    return $directory
}

function Publish-Build([string]$Directory) {
    Invoke-Checked 'powershell.exe' @('-NoProfile','-ExecutionPolicy','Bypass','-File',
        $publish,'-BuildDir',$Directory,'-SkipBuild')
}

if (!(Test-Path -LiteralPath (Join-Path $engine 'CMakeLists.txt'))) { throw "OpenClonk checkout missing at $engine." }
if ($Check) {
    foreach ($path in @($cmake, $c4group, $publish, (Join-Path $native 'CMakeCache.txt'),
            (Join-Path $web 'CMakeCache.txt'), (Join-Path $installed 'openclonk.exe'))) {
        if (!(Test-Path -LiteralPath $path -PathType Leaf)) { throw "Missing $path." }
    }
    Write-Output "Build tools, deployment script, and installation found for $Action."
    exit 0
}

if ($Action -eq 'RebuildLocal') {
    Invoke-Checked $cmake @('--build',$native,'--parallel','8','--target','openclonk','groups')
    $developmentExe = Join-Path $engine 'openclonk.exe'
    $compiledExe = Get-NativeBuildFile 'openclonk.exe'
    if (!(Test-Path -LiteralPath $developmentExe -PathType Leaf) -or
            (Get-FileHash -LiteralPath $compiledExe).Hash -ne (Get-FileHash -LiteralPath $developmentExe).Hash) {
        if (Get-Process openclonk -ErrorAction SilentlyContinue | Where-Object { $_.Path -eq $developmentExe }) {
            throw 'Close the development OpenClonk game before updating it.'
        }
        Copy-Item -LiteralPath $compiledExe -Destination $developmentExe -Force
        Write-Output "Updated the development executable at $developmentExe."
    }
    $exe = Join-Path $installed 'openclonk.exe'
    if (Get-Process openclonk -ErrorAction SilentlyContinue | Where-Object { $_.Path -eq $exe }) {
        throw 'Close the installed OpenClonk game before updating it.'
    }
    $files = @('openclonk.exe','SDL3.dll','Arena.ocf','Decoration.ocd','Defense.ocf','Graphics.ocg',
        'Material.ocg','Missions.ocf','Objects.ocd','Parkour.ocf','Sound.ocg','System.ocg',
        'Tutorials.ocf','Worlds.ocf')
    $backup = Join-Path (Split-Path -Parent $installed) ('OpenClonk-SvenTwo-backup-' + (Get-Date -Format 'yyyyMMdd-HHmmss-fff'))
    $changed = foreach ($name in $files) {
        $source = Get-NativeBuildFile $name
        if (!(Test-Path -LiteralPath $source -PathType Leaf)) { throw "Build output missing: $source." }
        $target = Join-Path $installed $name
        if (!(Test-Path -LiteralPath $target -PathType Leaf) -or
                (Get-FileHash -LiteralPath $source).Hash -ne (Get-FileHash -LiteralPath $target).Hash) {
            $name
        }
    }
    if ($changed) {
        New-Item -ItemType Directory -Path $backup | Out-Null
        foreach ($name in $changed) {
            $target = Join-Path $installed $name
            if (Test-Path -LiteralPath $target) { Copy-Item -LiteralPath $target -Destination $backup }
        }
        foreach ($name in $changed) {
            Copy-Item -LiteralPath (Get-NativeBuildFile $name) -Destination (Join-Path $installed $name) -Force
        }
        Write-Output "Updated $installed. Previous files saved in $backup."
    } else {
        Write-Output 'The installation already matches the build.'
    }
} elseif ($Action -eq 'RebuildWeb') {
    $sdk = Join-Path $builds 'emsdk-4.0.23'
    $env:EMSDK = $sdk
    $env:EM_CONFIG = Join-Path $sdk '.emscripten'
    $env:Path = "$(Join-Path $sdk 'upstream/emscripten');$env:Path"
    Invoke-Checked $cmake @('--build',$web,'--parallel','8','--target','web-assets')
    Write-Output "Web build staged at $(New-StagedBuild $web)."
} else {
    $directory = Get-StagedBuild
    if ($Action -eq 'UploadScenarios' -or !$directory) {
        if (!$directory) { $directory = $web }
        $directory = New-StagedBuild $directory
    }
    Publish-Build $directory
}
