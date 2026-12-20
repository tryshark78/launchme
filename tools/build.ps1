param([switch]$Test)

$ErrorActionPreference = 'Stop'
$root = Split-Path -Parent $PSScriptRoot
$vs = Join-Path ${env:ProgramFiles} 'Microsoft Visual Studio\18\Community\Common7\IDE\CommonExtensions\Microsoft\CMake\CMake\bin'
# Build Tools, Professional and Enterprise also ship the VS 2026 CMake toolchain.
if (!(Test-Path -LiteralPath (Join-Path $vs 'cmake.exe'))) {
    $locator = Join-Path ${env:ProgramFiles(x86)} 'Microsoft Visual Studio\Installer\vswhere.exe'
    if (Test-Path -LiteralPath $locator) {
        $installation = & $locator -latest -products '*' -version '[18.0,19.0)' -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 Microsoft.VisualStudio.Component.VC.CMake.Project -property installationPath
        if ($installation) { $vs = Join-Path $installation 'Common7\IDE\CommonExtensions\Microsoft\CMake\CMake\bin' }
    }
}
$cmake = Join-Path $vs 'cmake.exe'
$ctest = Join-Path $vs 'ctest.exe'
$work = Join-Path $root 'build\temp\vs'
$runtime = Join-Path $root 'build\vs'

function Invoke-BuildTool([string]$Tool, [string[]]$Arguments) {
    & $Tool @Arguments
    if ($LASTEXITCODE -ne 0) { throw "$Tool failed ($LASTEXITCODE)" }
}

if (!(Test-Path -LiteralPath $cmake)) { throw "Visual Studio 2026 CMake not found: $cmake" }
if (!(Test-Path -LiteralPath $root -PathType Container)) { throw "Repository directory not found: $root" }
Invoke-BuildTool $cmake @('-E', 'make_directory', (Join-Path $root 'build\temp'))

# Migrate the old in-place CMake build without deleting its files or captures.
if (Test-Path -LiteralPath (Join-Path $runtime 'CMakeCache.txt')) {
    $archive = Join-Path $root ('build\temp\previous-' + [guid]::NewGuid().ToString('N'))
    Invoke-BuildTool $cmake @('-E', 'rename', $runtime, $archive)
}

Invoke-BuildTool $cmake @('-S', $root, '-B', $work, '-G', 'Visual Studio 18 2026', '-A', 'x64', '-DLAUNCHME_STATIC_RUNTIME=ON')
if ($Test) {
    Invoke-BuildTool $cmake @('--build', $work, '--config', 'Release', '--parallel')
    Invoke-BuildTool $ctest @('--test-dir', $work, '-C', 'Release', '--output-on-failure', '-j', '8')
} else {
    Invoke-BuildTool $cmake @('--build', $work, '--config', 'Release', '--target', 'launchme', '--parallel')
}
Invoke-BuildTool $cmake @('--install', $work, '--config', 'Release', '--component', 'Runtime', '--prefix', $runtime)
# This build contains local features absent from the upstream binary.
Set-Content -LiteralPath (Join-Path $runtime 'launchme.local-build') -Encoding Ascii -Value 'Update by merging upstream sources and rebuilding.'
# Extras built only on this machine (local/CMakeLists.txt); installs nothing without them.
Invoke-BuildTool $cmake @('--install', $work, '--config', 'Release', '--component', 'Local', '--prefix', $runtime)
"Ready: $(Join-Path $runtime 'launchme.exe')"
