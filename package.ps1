# Run from PowerShell 7 in a clean checkout. Never package a working profile.
[CmdletBinding()]
param([string]$Destination,[switch]$TestInstaller)
$ErrorActionPreference='Stop'
$src=Join-Path $PSScriptRoot 'src'
if(!$Destination){$Destination=Join-Path $PSScriptRoot ('dist/'+(Get-Date -Format 'yyyyMMdd-HHmmss'))}
if(Test-Path -LiteralPath $Destination){throw 'Choose a new output folder. Existing builds are preserved.'}
& "$src/build.cmd" portable
if($LASTEXITCODE){throw 'Compilation failed'}
$dist=New-Item -ItemType Directory -Path $Destination
$v=(Get-Item "$src/portable/ZoriDesk.exe").VersionInfo
$number=if($v.FileBuildPart){"$($v.FileMinorPart).$($v.FileBuildPart)"}else{"$($v.FileMinorPart)"}
if($v.FileMajorPart){$number=$v.ProductVersion}
$bundle=Join-Path $dist.FullName "ZoriDesk-$number-Portable"
New-Item -ItemType Directory -Path $bundle|Out-Null
Copy-Item -LiteralPath "$src/portable/ZoriDesk.exe","$src/README.txt","$src/README.en.txt","$src/Adwaita.txt","$src/VDA-LICENSE.txt" -Destination $bundle
Copy-Item -LiteralPath "$src/themes","$src/licenses" -Recurse -Destination $bundle
foreach($item in 'Appearance','Calendar','Alerts','Clipboard','Files','Exit','Find','Focus','Music','Notes','Power','Settings','Stopwatch','Style','Tasks','Themes','Timer','Tray','Widgets'){
 $command=if($item -eq 'Exit'){'quit'}else{$item.ToLowerInvariant()}
 Set-Content -LiteralPath "$bundle/$item.cmd" -Encoding ascii -Value @('@echo off',('start "" "%~dp0ZoriDesk.exe" --'+$command))
}
if(Test-Path -LiteralPath "$bundle/Data"){throw 'Unexpected user data in staging directory'}
Compress-Archive -LiteralPath $bundle -DestinationPath "$bundle.zip"
Copy-Item -LiteralPath "$bundle/ZoriDesk.exe" -Destination "$bundle.exe"
$zip=[IO.Compression.ZipFile]::OpenRead("$bundle.zip")
try{
 $entries=$zip.Entries
 if($entries.FullName -match '[/\\]Data[/\\]|\.ini|\.dat$|\.yaml|\.mp4'){throw 'Unexpected file in zip'}
 if(!($entries.FullName -match '[/\\]ZoriDesk\.exe$')){throw 'Missing executable'}
}finally{$zip.Dispose()}
Get-FileHash -LiteralPath "$bundle.zip","$bundle.exe"|Select-Object Hash,Path
& "$PSScriptRoot/installer/build.ps1" -Destination $dist.FullName -Test:$TestInstaller
