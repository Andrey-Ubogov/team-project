$ErrorActionPreference = "Stop"
$netDir = "C:\Program Files\dotnet\shared\Microsoft.NETCore.App\8.0.21"
$csc = "C:\Program Files\Microsoft Visual Studio\2022\Community\MSBuild\Current\Bin\Roslyn\csc.exe"
$refs = Get-ChildItem "$netDir\System.*.dll" | Where-Object { $_.Name -notmatch '\.Native\.dll$' } | ForEach-Object { "/r:$($_.FullName)" }
$refs += "/r:$netDir\netstandard.dll"
$refs += "/r:$netDir\mscorlib.dll"
$sources = Get-ChildItem -Filter "*.cs" | ForEach-Object { $_.FullName }
& $csc -nologo -nostdlib -noconfig -langversion:12 -nullable:enable -out:SmartHomeSimulator.dll $refs $sources
if ($LASTEXITCODE -ne 0) { exit $LASTEXITCODE }
Write-Output "Build succeeded: SmartHomeSimulator.dll"
