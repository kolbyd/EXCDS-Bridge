$ErrorActionPreference = "Stop"
$root = Split-Path -Parent $PSScriptRoot
$sub = Join-Path $root "socket.io-client-cpp"
$header = Join-Path $sub "src\sio_socket.h"
$patch = Join-Path $root "patches\socket.io-deferred-ack.patch"

if (-not (Test-Path $header)) {
	throw "socket.io-client-cpp is missing. Run git submodule update --init --recursive."
}
if (-not (Test-Path $patch)) {
	throw "Socket.IO deferred-ack patch is missing: $patch"
}

if (Select-String -Path $header -Pattern "void defer_ack\(\);" -Quiet) {
	Write-Host "Socket.IO deferred-ack patch already applied"
	exit 0
}

git -C $sub apply --whitespace=nowarn $patch
if ($LASTEXITCODE -ne 0) {
	throw "Failed to apply Socket.IO deferred-ack patch"
}
Write-Host "Applied Socket.IO deferred-ack patch"
