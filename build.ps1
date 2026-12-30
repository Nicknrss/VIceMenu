# Compila o VIceMenu e roda os testes. Precisa do Visual Studio 2022 Build Tools com C++ e CMake.
#   .\build.ps1            compila e testa
#   .\build.ps1 -Preview   também gera as imagens do visual em build\preview
param([switch]$Preview)
$ErrorActionPreference = 'Stop'
$root = $PSScriptRoot
$build = Join-Path $root 'build'

$vswhere = Join-Path ${env:ProgramFiles(x86)} 'Microsoft Visual Studio\Installer\vswhere.exe'
$vs = & $vswhere -latest -products * -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath
if (-not $vs) { throw 'Visual Studio 2022 Build Tools com C++ não encontrado.' }
cmd /c "`"$vs\VC\Auxiliary\Build\vcvars64.bat`" >nul && set" | ForEach-Object {
    if ($_ -match '^([^=]+)=(.*)$') { Set-Item -Path "env:$($Matches[1])" -Value $Matches[2] }
}
$cmake = Join-Path $vs 'Common7\IDE\CommonExtensions\Microsoft\CMake\CMake\bin'
$ninja = Join-Path $vs 'Common7\IDE\CommonExtensions\Microsoft\CMake\Ninja\ninja.exe'

& "$cmake\cmake.exe" -S $root -B $build -G Ninja "-DCMAKE_MAKE_PROGRAM=$ninja" -DCMAKE_BUILD_TYPE=Release
if ($LASTEXITCODE) { throw 'O CMake falhou.' }
& "$cmake\cmake.exe" --build $build
if ($LASTEXITCODE) { throw 'A compilação falhou.' }
& "$cmake\ctest.exe" --test-dir $build --output-on-failure -j 3
if ($LASTEXITCODE) { throw 'Os testes falharam.' }
if ($Preview) { & "$build\preview.exe" "$build\preview" "$root\data\VIceMenu\images\header.png" }
