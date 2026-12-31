param([string]$Source="$PSScriptRoot/../../src")
$ErrorActionPreference='Stop'
$src=Get-Content "$Source/main.cpp" -Raw -Encoding utf8
function Read-Part([string]$start,[string]$end){
 $i=$src.IndexOf($start)
 if($i -lt 0){throw "Missing $start"}
 $j=$src.IndexOf($end,$i)
 if($j -lt 0){throw "Missing $end"}
 return $src.Substring($i,$j-$i)
}
$load=Read-Part 'void loadPins(){' 'void tip('
$dock=Read-Part 'int indexOf(const vector<App>&' 'void unreg()'
$template=Get-Content "$PSScriptRoot/test.cpp" -Raw -Encoding utf8
$file=Join-Path ([IO.Path]::GetTempPath()) ('dock-id-'+[guid]::NewGuid().ToString()+'.cpp')
try{
 Set-Content -LiteralPath $file -Value ($template.Replace('// TEST_DOCK_CODE',$load+$dock)) -Encoding utf8
 & "$PSScriptRoot/test.cmd" (Resolve-Path $Source).Path $file
 if($LASTEXITCODE){throw 'Failure in dock identity tests'}
}finally{
 if(Test-Path -LiteralPath $file){Remove-Item -LiteralPath $file}
}
