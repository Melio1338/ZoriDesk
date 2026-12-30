$ErrorActionPreference='Stop'
Set-Location $PSScriptRoot
function Get-Snippet($file,$start,$stop){
 $s=(Get-Content "../../src/$file" -Raw -Encoding UTF8).Replace("`r","")
 $i=$s.IndexOf($start)
 if($i -lt 0){throw "no prefix $start"}
 $j=$s.IndexOf($stop,$i+$start.Length)
 if($j -lt 0){throw "no suffix $stop"}
 return $s.Substring($i,$j-$i)
}
$m=Get-Snippet 'main.cpp' ' TaskAction task(h);' ' else if(sel==7)'
$d=Get-Snippet 'resident.h' '   vector<pair<int,wstring>> items={{1,ZL(L"Новое окно"' '   if(choice==4)'
Set-Content menus.inc ("void mainMenu(HWND h){App a;vector<pair<int,wstring>> opts;POINT p{};`n"+$m+"`n}`nint dockMenu(HWND target){App a;HWND h=OV;POINT p{};`n"+$d+"`nreturn 0;}`n") -Encoding utf8
.\test.cmd
exit $LASTEXITCODE
