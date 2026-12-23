$ErrorActionPreference = "Stop"
$root = Split-Path -Parent $PSScriptRoot
$header = Join-Path $root "EXCDS-Bridge\sentry_dsn.h"
$dsn = ""
if ($env:SENTRY_DSN) {
	$dsn = $env:SENTRY_DSN.Trim()
}
$escaped = $dsn.Replace("\", "\\").Replace('"', '\"')
$content = @"
#pragma once
#define EXCDS_SENTRY_DSN "$escaped"
"@
$existing = ""
if (Test-Path $header) {
	$existing = Get-Content -Raw -Path $header
}
if ($existing -ne $content) {
	Set-Content -Path $header -Value $content -NoNewline -Encoding ASCII
}
