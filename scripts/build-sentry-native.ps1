param(
	[ValidateSet("Win32", "x64")]
	[string]$Platform = "Win32"
)

$ErrorActionPreference = "Stop"
$root = Split-Path -Parent $PSScriptRoot
$version = "0.17.8"
$sourceDir = Join-Path $root "third_party\sentry-native"
$buildDir = Join-Path $root "third_party\sentry-build-$Platform"

function Find-CMake {
	$vswhere = Join-Path ${env:ProgramFiles(x86)} "Microsoft Visual Studio\Installer\vswhere.exe"
	$vsRoot = $null
	if (Test-Path $vswhere) {
		$vsRoot = & $vswhere -latest -products * -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath
	}

	$candidates = @(
		$env:CMAKE,
		"cmake"
	)
	if ($vsRoot) {
		$candidates += (Join-Path $vsRoot "Common7\IDE\CommonExtensions\Microsoft\CMake\CMake\bin\cmake.exe")
	}
	$candidates += @(
		"${env:ProgramFiles}\Microsoft Visual Studio\2022\Community\Common7\IDE\CommonExtensions\Microsoft\CMake\CMake\bin\cmake.exe",
		"${env:ProgramW6432}\Microsoft Visual Studio\2022\Community\Common7\IDE\CommonExtensions\Microsoft\CMake\CMake\bin\cmake.exe",
		"${env:ProgramFiles}\Microsoft Visual Studio\2022\Professional\Common7\IDE\CommonExtensions\Microsoft\CMake\CMake\bin\cmake.exe",
		"${env:ProgramW6432}\Microsoft Visual Studio\2022\Professional\Common7\IDE\CommonExtensions\Microsoft\CMake\CMake\bin\cmake.exe",
		"${env:ProgramFiles}\Microsoft Visual Studio\2022\Enterprise\Common7\IDE\CommonExtensions\Microsoft\CMake\CMake\bin\cmake.exe",
		"${env:ProgramW6432}\Microsoft Visual Studio\2022\Enterprise\Common7\IDE\CommonExtensions\Microsoft\CMake\CMake\bin\cmake.exe",
		"${env:ProgramFiles(x86)}\Microsoft Visual Studio\2022\BuildTools\Common7\IDE\CommonExtensions\Microsoft\CMake\CMake\bin\cmake.exe"
	)
	foreach ($candidate in $candidates) {
		if (-not $candidate) { continue }
		$command = Get-Command $candidate -ErrorAction SilentlyContinue
		if ($command) { return $command.Source }
		if (Test-Path $candidate) { return $candidate }
	}
	throw "CMake was not found. Install Visual Studio C++ CMake tools or put cmake on PATH."
}

$cmake = Find-CMake

if (-not (Test-Path (Join-Path $sourceDir "CMakeLists.txt"))) {
	New-Item -ItemType Directory -Force -Path (Join-Path $root "third_party") | Out-Null
	git clone --depth 1 --branch $version https://github.com/getsentry/sentry-native.git $sourceDir
	if ($LASTEXITCODE -ne 0) { throw "Failed to clone sentry-native $version" }
	Push-Location $sourceDir
	try {
		git submodule update --init --recursive
		if ($LASTEXITCODE -ne 0) { throw "Failed to update sentry-native submodules" }
	}
	finally {
		Pop-Location
	}
}

$needConfigure = -not (Test-Path (Join-Path $buildDir "CMakeCache.txt"))
if ($needConfigure) {
	& $cmake -S $sourceDir -B $buildDir -A $Platform `
		-DSENTRY_BUILD_SHARED_LIBS=OFF `
		-DSENTRY_BACKEND=none `
		-DSENTRY_TRANSPORT=winhttp `
		-DSENTRY_BUILD_EXAMPLES=OFF `
		-DSENTRY_BUILD_TESTS=OFF
	if ($LASTEXITCODE -ne 0) { throw "sentry-native configure failed" }
}

foreach ($config in @("Debug", "Release")) {
	& $cmake --build $buildDir --config $config --target sentry
	if ($LASTEXITCODE -ne 0) { throw "sentry-native $config build failed" }
}

Write-Host "sentry-native $version ready for $Platform"
