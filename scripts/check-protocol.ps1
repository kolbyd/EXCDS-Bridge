$ErrorActionPreference = "Stop"
$root = Join-Path $PSScriptRoot "..\protocol"
$lockPath = Join-Path $root "protocol.lock"
if (-not (Test-Path $lockPath)) {
  throw "protocol/protocol.lock is missing"
}

$skip = @(
  "manifest.json",
  "protocol.lock",
  "bridge-events.json",
  "BridgeProtocol.h"
)

function Get-NormalizedBytes([string]$Path) {
  $text = [System.IO.File]::ReadAllText($Path)
  $normalized = $text -replace "`r`n", "`n"
  return [System.Text.Encoding]::UTF8.GetBytes($normalized)
}

function Get-Sha256Hex([byte[]]$Bytes) {
  $sha = [System.Security.Cryptography.SHA256]::Create()
  try {
    return ([System.BitConverter]::ToString($sha.ComputeHash($Bytes))).Replace("-", "").ToLowerInvariant()
  } finally {
    $sha.Dispose()
  }
}

$files = Get-ChildItem -Path $root -Recurse -File | Where-Object {
  $skip -notcontains $_.Name
} | ForEach-Object {
  $rel = $_.FullName.Substring((Resolve-Path $root).Path.Length + 1).Replace("\", "/")
  [PSCustomObject]@{ Rel = $rel; Path = $_.FullName }
} | Sort-Object Rel

$tree = [System.Security.Cryptography.SHA256]::Create()
$concat = New-Object System.Collections.Generic.List[byte]
foreach ($file in $files) {
  $fileHash = Get-Sha256Hex (Get-NormalizedBytes $file.Path)
  $concat.AddRange([System.Text.Encoding]::UTF8.GetBytes($file.Rel))
  $concat.Add(0)
  $concat.AddRange([System.Text.Encoding]::UTF8.GetBytes($fileHash))
  $concat.Add(0)
}
$hash = Get-Sha256Hex $concat.ToArray()
$lock = Get-Content $lockPath -Raw | ConvertFrom-Json
if ($lock.hash -ne $hash) {
  throw "protocol.lock hash mismatch: lock $($lock.hash) != tree $hash"
}
Write-Host "protocol ok $hash"
