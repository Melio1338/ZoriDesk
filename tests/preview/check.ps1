param([string]$Source="$PSScriptRoot/../../src/dockpreview.h")
$ErrorActionPreference='Stop'
Push-Location $PSScriptRoot
try{
 $src=Get-Content $Source -Raw -Encoding utf8
 function Read-Part($from,$to){
  $i=$src.IndexOf($from)
  if($i -lt 0){throw "Missing $from"}
  $j=$src.IndexOf($to,$i)
  if($j -le $i){throw "Missing $to"}
  $src.Substring($i,$j-$i)
 }
 $setup=Read-Part 'int slot=' 'ULONGLONG leftAt'
 $setup+=Read-Part 'void cycleIcon(' 'void renderThumbs('
 $reset=Read-Part ' closeHot=closeDown=false;down=hot=-1;' 'LRESULT CALLBACK proc'
 $events=Read-Part ' case WM_MOUSEWHEEL:' ' case WM_PAINT:'
 Set-Content preview.inc ($setup+"void page(){"+$reset+"int eventForTest(UINT msg,LPARAM lp,WPARAM wp=0){HWND h=popup;switch(msg){"+$events+"}return 0;}") -Encoding utf8
 & .\test.cmd
 if($LASTEXITCODE){throw 'Preview checks failed'}
}finally{Pop-Location}
