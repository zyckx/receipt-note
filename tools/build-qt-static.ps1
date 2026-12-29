$ErrorActionPreference = 'Stop'
$root = Join-Path (Split-Path $PSScriptRoot) 'build\qt-static'
$source = Join-Path $root 'qtbase-everywhere-src-6.10.2'
$build = Join-Path $root 'obj'
$prefix = Join-Path $root 'install'
$archive = Join-Path $root 'qtbase.tar.xz'
New-Item -ItemType Directory -Path $root -Force | Out-Null
if (!(Test-Path -LiteralPath $archive)) {
    curl.exe -fsSL --retry 2 -o $archive 'https://download.qt.io/archive/qt/6.10/6.10.2/submodules/qtbase-everywhere-src-6.10.2.tar.xz'
    if ($LASTEXITCODE) { throw 'Qt source download failed' }
}
if ((Get-FileHash -LiteralPath $archive).Hash -ne 'aeb78d29291a2b5fd53cb55950f8f5065b4978c25fb1d77f627d695ab9adf21e') {
    throw 'Qt source SHA-256 mismatch'
}
if (!(Test-Path -LiteralPath $source)) {
    tar.exe -xf $archive -C $root
    if ($LASTEXITCODE) { throw 'Qt source extraction failed' }
}
$vswhere = Join-Path ${env:ProgramFiles(x86)} 'Microsoft Visual Studio\Installer\vswhere.exe'
$vs = & $vswhere -latest -products '*' -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 Microsoft.VisualStudio.Component.VC.CMake.Project -property installationPath
if (!$vs) { throw 'Install Visual Studio with MSVC x64 and CMake tools.' }
& "$vs\Common7\Tools\Launch-VsDevShell.ps1" -Arch amd64 -HostArch amd64 -SkipAutomaticLocation -NoLogo
$cmakeDir = "$vs\Common7\IDE\CommonExtensions\Microsoft\CMake"
$env:Path = "$cmakeDir\CMake\bin;$cmakeDir\Ninja;$env:Path"
cmake.exe -S $source -B $build -G Ninja "-DCMAKE_INSTALL_PREFIX=$prefix" -DCMAKE_BUILD_TYPE=Release `
    -DBUILD_SHARED_LIBS=OFF -DFEATURE_static_runtime=ON -DCMAKE_MSVC_RUNTIME_LIBRARY=MultiThreaded `
    -DQT_BUILD_EXAMPLES=OFF -DQT_BUILD_TESTS=OFF -DQT_UNITY_BUILD=ON -DQT_UNITY_BUILD_BATCH_SIZE=8 `
    -DFEATURE_optimize_size=ON -DFEATURE_dbus=OFF -DFEATURE_sql=OFF -DFEATURE_printsupport=OFF `
    -DFEATURE_openssl=OFF -DFEATURE_vulkan=OFF -DINPUT_opengl=no -DFEATURE_icu=OFF `
    -DFEATURE_concurrent=OFF -DFEATURE_zstd=OFF -DFEATURE_testlib=ON -DFEATURE_network=ON
if ($LASTEXITCODE) { throw 'Qt configure failed' }
cmake.exe --build $build --parallel 16
if ($LASTEXITCODE) { throw 'Qt build failed' }
cmake.exe --install $build
if ($LASTEXITCODE) { throw 'Qt installation failed' }
foreach ($rel in 'lib\Qt6Core.lib', 'lib\Qt6Gui.lib', 'lib\Qt6Widgets.lib', 'lib\Qt6Network.lib', 'lib\Qt6Test.lib', 'plugins\platforms\qwindows.lib') {
    Get-Item -LiteralPath (Join-Path $prefix $rel) | Select-Object FullName, Length
}
