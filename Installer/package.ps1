# Builds and tests the Release version, then makes the installer and a portable zip in dist\.
# Needs Inno Setup 6: winget install JRSoftware.InnoSetup

$ErrorActionPreference = 'Stop'
$root = Split-Path $PSScriptRoot
$dist = Join-Path $root 'dist'
$artefacts = Join-Path $root 'build\Afterglow_artefacts\Release'

function Assert-Success ([string] $step) {
    if ($LASTEXITCODE -ne 0) { throw "$step failed" }
}

$match = Select-String -Path "$root\CMakeLists.txt" -Pattern 'project\(AFTERGLOW VERSION (\d+\.\d+\.\d+)'
$version = $match.Matches[0].Groups[1].Value

$compiler = "$env:LOCALAPPDATA\Programs\Inno Setup 6\ISCC.exe", "${env:ProgramFiles(x86)}\Inno Setup 6\ISCC.exe" |
    Where-Object { Test-Path $_ } | Select-Object -First 1
if (-not $compiler) { throw 'Inno Setup 6 is missing. Install it with: winget install JRSoftware.InnoSetup' }

Push-Location $root
try {
    cmake --preset vs2022
    Assert-Success 'Configuring'
    # From scratch, because Visual Studio doesn't notice when only the version number changes.
    cmake --build --preset release --clean-first
    Assert-Success 'Building'
    & "$root\build\AfterglowTests_artefacts\Release\AfterglowTests.exe" --plugin "$artefacts\AFTERGLOW Link.vst3" | Select-Object -Last 1
    Assert-Success 'Testing'

    $built = (Get-Item "$artefacts\AFTERGLOW.exe").VersionInfo.FileVersion
    if ($built -ne $version) { throw "The app says it is version $built, not $version" }

    New-Item -ItemType Directory -Force $dist | Out-Null
    & $compiler /Qp "/DAppVersion=$version" "$PSScriptRoot\Afterglow.iss"
    Assert-Success 'Making the installer'
    Compress-Archive -Path "$artefacts\AFTERGLOW.exe", "$artefacts\AFTERGLOW Link.vst3", "$root\LICENSE" -DestinationPath "$dist\AFTERGLOW-$version-Portable.zip" -Force
}
finally {
    Pop-Location
}

Get-ChildItem $dist -Filter "AFTERGLOW-$version-*" | Get-FileHash | ForEach-Object { '{0}  {1}' -f $_.Hash, (Split-Path $_.Path -Leaf) }
