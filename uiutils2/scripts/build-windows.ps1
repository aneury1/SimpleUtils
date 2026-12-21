[CmdletBinding()]
param(
    [ValidateSet('msvc','clang')][string]$Compiler='msvc',
    [ValidateSet('Release','Debug')][string]$Configuration='Release',
    [ValidateSet('x64','arm64')][string]$Architecture='x64',
    [switch]$Shared, [switch]$NoTest, [switch]$Ninja,
    [string]$VcpkgRoot=$env:VCPKG_ROOT,
    [string]$BuildDirectory, [string]$InstallPrefix, [int]$Jobs=3,
    [string[]]$CMakeOptions=@()
)
$ErrorActionPreference='Stop'
$Root=(Resolve-Path (Join-Path $PSScriptRoot '..')).Path
function Invoke-simpleutilsTool([string]$Program, [string[]]$Arguments) {
    & $Program @Arguments
    if($LASTEXITCODE -ne 0){throw "$Program failed ($LASTEXITCODE)"}
}
$Kind=if($Shared){'shared'}else{'static'}
$Generator=if($Ninja){'ninja'}else{'vs'}
if(!$BuildDirectory){$BuildDirectory=Join-Path $Root "build\windows-$Architecture-$Compiler-$Kind-$Generator-$Configuration"}
$Options=@('-S',$Root,'-B',$BuildDirectory,"-DCMAKE_BUILD_TYPE=$Configuration",
    "-Dsimpleutils_BUILD_SHARED=$($Shared.IsPresent)","-DBUILD_TESTING=$(!$NoTest)",'-DCMAKE_EXPORT_COMPILE_COMMANDS=ON')
if($Ninja){
    if(!$env:VSCMD_VER){throw 'Start Developer PowerShell for Visual Studio to use Ninja.'}
    $Options+=@('-G','Ninja')
    if($Compiler -eq 'clang'){$Options+=@('-DCMAKE_C_COMPILER=clang-cl','-DCMAKE_CXX_COMPILER=clang-cl')}
}else{
    $Options+=@('-A',$Architecture)
    if($Compiler -eq 'clang'){$Options+=@('-T','ClangCL')}
}
if($VcpkgRoot -and (Test-Path (Join-Path $Root 'vcpkg.json'))){
    $Toolchain=Join-Path $VcpkgRoot 'scripts/buildsystems/vcpkg.cmake'
    if(!(Test-Path $Toolchain)){throw 'Invalid vcpkg root.'}
    $Options+=@("-DCMAKE_TOOLCHAIN_FILE=$Toolchain","-DVCPKG_TARGET_TRIPLET=$Architecture-windows")
}
Invoke-simpleutilsTool cmake ($Options+$CMakeOptions)
Invoke-simpleutilsTool cmake @('--build',$BuildDirectory,'--config',$Configuration,'--parallel',"$Jobs")
if(!$NoTest){Invoke-simpleutilsTool ctest @('--test-dir',$BuildDirectory,'-C',$Configuration,'--output-on-failure','--no-tests=error')}
if($InstallPrefix){Invoke-simpleutilsTool cmake @('--install',$BuildDirectory,'--config',$Configuration,'--prefix',$InstallPrefix)}
Write-Host "Build: $BuildDirectory"
