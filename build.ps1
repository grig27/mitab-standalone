param(
    [ValidateSet('Win32','x64')][string]$Arch = 'Win32',
    [int]$Jobs = 4,
    [ValidateSet("Debug","Release")][string]$Config = "Debug",
    [switch]$GenerateOnly,
    [switch]$OpenIDE
)
$ErrorActionPreference = 'Stop'
Set-Location $PSScriptRoot
$root = $PSScriptRoot.Replace('\','/')
$work = "$root/build-unified/$Arch"
$dist = "$root/dist/$Arch"
$gen = 'Visual Studio 15 2017'
function Run([string]$exe, [string[]]$argv) {
    & $exe @argv
    if ($LASTEXITCODE -ne 0) { throw "$exe failed ($LASTEXITCODE)" }
}
Run git @('submodule','update','--init','--','upstream/gdal','upstream/proj')
foreach ($pair in @(@('gdal','c8b4c45fca87d3e6fbf80e7a7898b8a661ad0edc'),@('proj','875a485fa5ef435c57f7682f904dd31ca92253ab'))) {
    $actual = & git -C "upstream/$($pair[0])" rev-parse HEAD
    if ($LASTEXITCODE -ne 0 -or $actual -ne $pair[1]) { throw "Unexpected $($pair[0]) revision: $actual. Fix the gitlink first." }
}
$src = "$root/third_party/sqlite"
New-Item -ItemType Directory -Force $src,$work,$dist | Out-Null
if (!(Test-Path "$src/sqlite3.c") -or !(Test-Path "$src/sqlite3.h") -or !(Test-Path "$src/shell.c") -or !(Test-Path "$src/sqlite3ext.h")) {
    $zip = "$work/sqlite.zip"
    Run curl.exe @('--fail','--location','https://www.sqlite.org/2024/sqlite-amalgamation-3460100.zip','-o',$zip)
    Expand-Archive -Path $zip -DestinationPath "$work/sqlite-source" -Force
    Copy-Item "$work/sqlite-source/sqlite-amalgamation-3460100/*" $src -Force
}
if (!(Select-String -Path "$src/sqlite3.h" -Pattern '^#define SQLITE_VERSION +"3\.46\.1"' -Quiet)) { throw 'Wrong SQLite version' }
$common = @('-G',$gen,'-A',$Arch,'-DCMAKE_IGNORE_PREFIX_PATH=C:/NextGIS')
Run cmake (@('-S',$src,'-B',"$work/sqlite") + $common)
Run cmake @('--build',"$work/sqlite",'--config','Release','--parallel',"$Jobs")
$sqlib = "$work/sqlite/Release/sqlite3.lib"
$sqlexe = "$work/sqlite/Release/sqlite3.exe"
$solution = "$work/solution"
Run cmake (@('-S',$root,'-B',$solution) + $common + @("-DEXE_SQLITE3=$sqlexe",'-DBUILD_TESTING=ON'))
$sln = "$solution/mitab_standalone.sln"
if (!(Test-Path $sln)) { throw "Solution not found: $sln" }
Write-Host "Solution: $sln"
if (!$GenerateOnly) {
    Run cmake @('--build',$solution,'--config',$Config,'--parallel',"$Jobs")
    $db = Get-ChildItem "$solution/proj" -Recurse -Filter proj.db | Select-Object -First 1
    if (!$db) { throw 'proj.db not found' }
    $env:PROJ_DATA = $db.DirectoryName
    Run ctest @('--test-dir',$solution,'-C',$Config,'--output-on-failure')
    $out = "$dist/$Config"
    New-Item -ItemType Directory -Force $out | Out-Null
    foreach ($name in @('mitab.dll','mitab.lib')) { Copy-Item "$solution/$Config/$name" $out -Force }
    Copy-Item $db.FullName $out -Force
    if (Test-Path "$solution/$Config/mitab.pdb") { Copy-Item "$solution/$Config/mitab.pdb" $out -Force }
}
if ($OpenIDE) { Invoke-Item $sln }
