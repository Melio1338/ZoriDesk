$ErrorActionPreference='Stop'
Push-Location $PSScriptRoot
$folder=Join-Path ([IO.Path]::GetTempPath()) ('ZoriDesk тест '+[guid]::NewGuid().ToString())
try {
 & .\test.cmd
 if($LASTEXITCODE){throw 'Build failed'}
 New-Item -ItemType Directory -Path $folder | Out-Null
 $exe=Join-Path $folder 'pin-test.exe'
 Copy-Item -LiteralPath .\pin-test.exe -Destination $exe
 Set-Content -LiteralPath "$folder/test.cpp" -Value '// ignored'
 New-Item -ItemType Directory -Path "$folder/folder.exe" | Out-Null
 $ws=New-Object -ComObject WScript.Shell
 foreach($n in 'Ярлык','Опции'){
  $lnk=$ws.CreateShortcut("$folder\$n.lnk")
  $lnk.TargetPath=$exe
  if($n -eq 'Опции'){$lnk.Arguments='--example'}
  $lnk.Save()
 }
 & $exe $folder
 if($LASTEXITCODE){throw 'File pin checks failed'}
} finally {
 Pop-Location
 if(Test-Path -LiteralPath $folder){
  foreach($n in 'Ярлык.lnk','Опции.lnk','test.cpp','pin-test.exe','folder.exe'){
   $item=Join-Path $folder $n
   if(Test-Path -LiteralPath $item){Remove-Item -LiteralPath $item}
  }
  [IO.Directory]::Delete($folder)
 }
}
