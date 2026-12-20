$ErrorActionPreference = 'Stop'
$scenarios = (Resolve-Path -LiteralPath (Join-Path $PSScriptRoot '../..')).ProviderPath
$repo = Join-Path (Split-Path -Parent $scenarios) 'openclonk'

function Invoke-Git {
    & git -C $repo @args
    if ($LASTEXITCODE -ne 0) { throw "Git $($args[0]) failed with exit code $LASTEXITCODE." }
}

function Test-Ancestor([string]$Older, [string]$Newer) {
    & git -C $repo merge-base --is-ancestor $Older $Newer
    if ($LASTEXITCODE -gt 1) { throw 'Could not compare Git history.' }
    return $LASTEXITCODE -eq 0
}

if (!(Test-Path -LiteralPath (Join-Path $repo 'CMakeLists.txt'))) {
    throw "OpenClonk checkout missing at $repo."
}

$originUrl = Invoke-Git remote get-url origin
if ($originUrl -notmatch '^(https://github\.com/|git@github\.com:)openclonk/openclonk(\.git)?/?$') {
    throw "The engine checkout's origin should point to openclonk/openclonk. Found $originUrl."
}
Invoke-Git fetch origin '+refs/heads/master:refs/remotes/origin/master'
$local = Invoke-Git rev-parse --verify refs/heads/master
$target = Invoke-Git rev-parse --verify refs/remotes/origin/master

if ($local -ne $target) {
    if (!(Test-Ancestor $local $target)) {
        throw 'Local master has commits outside the chosen remote master. Review them before merging or rebasing.'
    }
    $masterPath = $null
    foreach ($line in (Invoke-Git -c core.quotePath=false worktree list --porcelain)) {
        if ($line.StartsWith('worktree ')) { $worktree = $line.Substring(9) }
        if ($line -eq 'branch refs/heads/master') { $masterPath = $worktree; break }
    }
    if ($masterPath) {
        & git -C $masterPath merge --ff-only $target
        if ($LASTEXITCODE -ne 0) { throw 'The master fast-forward failed.' }
    } else {
        Invoke-Git update-ref -m 'Update to latest OpenClonk master' refs/heads/master $target $local
    }
    Write-Output "Updated local master to $($target.Substring(0, 9))."
} else {
    Write-Output "Local master is already current at $($target.Substring(0, 9))."
}

$head = Invoke-Git rev-parse --abbrev-ref HEAD
if ($head -ne 'master') {
    $behind, $ahead = (Invoke-Git rev-list --left-right --count 'master...HEAD') -split '\s+'
    Write-Output "Checked-out branch $head has $ahead local commit(s) and is $behind commit(s) behind master."
}
