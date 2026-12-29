# Interactive smoke test. The only target is created on our own worker thread.
$ErrorActionPreference='Stop'
Push-Location $PSScriptRoot
try {
 $src=Get-Content ../../src/switcher.h -Raw -Encoding utf8
 function Read-Section([string]$start,[string]$end){
  $i=$src.IndexOf($start)
  if($i -lt 0){throw "Missing $start"}
  $j=$src.IndexOf($end,$i)
  if($j -le $i){throw "Missing $end"}
  $src.Substring($i,$j-$i)
 }
 $alive=Read-Section 'bool onScreen(' 'int advance('
 $focus=Read-Section 'constexpr UINT_PTR focusTimer' 'void end(bool'
 Set-Content activate.inc -Value ($alive+$focus) -Encoding utf8
 & .\test.cmd
 if($LASTEXITCODE){throw 'Activation failed. Run on an unlocked desktop without concurrent input.'}
} finally { Pop-Location }
