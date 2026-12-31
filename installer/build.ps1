param([Parameter(Mandatory)][string]$Destination,[switch]$Test)
$ErrorActionPreference='Stop'
$src=(Resolve-Path (Join-Path $PSScriptRoot '../src')).Path
$csc="$env:windir\Microsoft.NET\Framework64\v4.0.30319\csc.exe"
$dest=(New-Item -ItemType Directory -Force -Path $Destination).FullName
& "$src\build.cmd"
if($LASTEXITCODE){throw 'Build failed'}
$version=(Get-Item "$src\build/ZoriDesk.exe").VersionInfo
$tag=$version.ProductVersion
if($tag -notmatch '^\d+\.\d+\.\d+(-beta)?$'){throw 'Invalid version'}
$work=New-Item -ItemType Directory -Path (Join-Path "$src\build" ([guid]::NewGuid().ToString('N')))
$stage=New-Item -ItemType Directory -Path "$work\payload"
Copy-Item "$src\build/ZoriDesk.exe","$src\README.txt","$src\README.en.txt","$src\Adwaita.txt","$src\VDA-LICENSE.txt","$src\themes","$src\licenses" -Destination $stage -Recurse
[IO.Compression.ZipFile]::CreateFromDirectory($stage.FullName,"$work\payload.zip")
Set-Content "$work\Version.cs" ('static class Build { public const string Version="'+$version.FileVersion+'"; }')
$argsCSC=@('/nologo','/utf8output','/platform:x64','/optimize+','/r:System.IO.Compression.dll','/r:System.IO.Compression.FileSystem.dll',"/resource:$work\payload.zip,payload","/win32icon:$src\zoridesk.ico","$work\Version.cs","$PSScriptRoot\Setup.cs")
if($Test){
 $fixture=New-Item -ItemType Directory "$work\fixture"
 & $csc /nologo /utf8output /target:winexe "/out:$fixture\ZoriDesk.exe" "$PSScriptRoot\Fixture.cs"
 if($LASTEXITCODE){throw 'Fixture compilation failed'}
 Copy-Item "$stage\themes" $fixture -Recurse
 [IO.Compression.ZipFile]::CreateFromDirectory($fixture.FullName,"$work\fixture.zip")
 $testArgs=$argsCSC -replace 'payload\.zip,payload','fixture.zip,payload'
 if(!($testArgs -match 'fixture\.zip,payload$')){throw 'Missing isolated test payload'}
 & $csc /define:QA /target:exe /main:Test "/out:$work\Check.exe" @testArgs "$PSScriptRoot\Test.cs"
 if($LASTEXITCODE){throw 'Test compilation failed'}
 & "$work\Check.exe"
 if($LASTEXITCODE){throw 'Installer check failed'}
}
$setup="$dest\ZoriDesk-$tag-Setup.exe"
& $csc /target:winexe "/out:$setup" @argsCSC
if($LASTEXITCODE){throw 'Setup compilation failed'}
Get-FileHash $setup
