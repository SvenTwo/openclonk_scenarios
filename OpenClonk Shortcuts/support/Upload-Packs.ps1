# Use the same private OpenSSH key handling as tools/web/sync-tonky.ps1.
$ErrorActionPreference = 'Stop'
$python = (Get-Command python.exe).Source
$arguments = @('-B', (Join-Path $PSScriptRoot 'sync_packs.py')) + $args
$Identity = $env:SYNC_PEM
if (!$Identity) { $Identity = Join-Path $PSScriptRoot '../../../awsIrcBouncer.pem' }
if (!(Test-Path -LiteralPath $Identity -PathType Leaf)) {
  & $python @arguments
  exit $LASTEXITCODE
}

$source = (Resolve-Path -LiteralPath $Identity).ProviderPath
$tempRoot = [System.IO.Path]::GetTempPath()
$folder = Join-Path $tempRoot ('openclonk-ssh-' + [guid]::NewGuid().ToString('N'))
$key = Join-Path $folder 'identity.pem'
$sid = [System.Security.Principal.WindowsIdentity]::GetCurrent().User
New-Item -ItemType Directory -Path $folder | Out-Null
try {
  $acl = [System.Security.AccessControl.DirectorySecurity]::new()
  $acl.SetOwner($sid)
  $acl.SetAccessRuleProtection($true, $false)
  $grant = [System.Security.AccessControl.FileSystemAccessRule]::new(
    $sid, 'FullControl', 'ContainerInherit,ObjectInherit', 'None', 'Allow'
  )
  $acl.AddAccessRule($grant)
  Set-Acl -LiteralPath $folder -AclObject $acl
  Copy-Item -LiteralPath $source -Destination $key
  $keyAcl = Get-Acl -LiteralPath $key
  $users = $keyAcl.GetAccessRules($true, $true, [System.Security.Principal.SecurityIdentifier])
  if ($users.Count -ne 1 -or $users[0].IdentityReference -ne $sid) {
    throw 'The temporary SSH key is not private to this Windows account.'
  }
  & $python @arguments --identity $key
  $status = $LASTEXITCODE
} finally {
  if (Test-Path -LiteralPath $key) { Remove-Item -LiteralPath $key -Force }
  Remove-Item -LiteralPath $folder
}
exit $status
