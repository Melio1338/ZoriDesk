$ErrorActionPreference='Stop'
Set-Location $PSScriptRoot
$s=(Get-Content ../../src/productivity.h -Raw -Encoding utf8).Replace("`r","")
function Get-Part([string]$a,[string]$b){$i=$s.IndexOf($a);$j=$s.IndexOf($b,$i);if($i -lt 0 -or $j -lt 0){throw $a};$s.Substring($i,$j-$i)}
$parts=(Get-Part 'inline int minutes=' 'inline wstring file()')+(Get-Part 'inline wstring clockText(' 'inline constexpr LabelSet<6> titles')+"void activate(int id){`n"+(Get-Part ([string][char]10+' if(page==5){') ' }else if(page>=3){')+"`n }}`nint key(WPARAM w,LPARAM l=0){UINT m=WM_KEYDOWN;`n"+(Get-Part ' if(m==WM_KEYDOWN&&page==5){' ' if(m==WM_MOUSEWHEEL&&page<=1)')+"`nreturn -1;}`n"+(Get-Part 'inline void destroy(){' 'if(window){dismiss();DestroyWindow')+"}"
Set-Content testparts.h $parts -Encoding utf8
.\test.cmd
exit $LASTEXITCODE

