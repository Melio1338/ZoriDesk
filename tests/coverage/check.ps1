$ErrorActionPreference='Stop'
Push-Location $PSScriptRoot
try {
 $src=Get-Content ../../src/fullscreen.h -Raw -Encoding utf8
 $i=$src.IndexOf('void edges(){')
 $j=$src.IndexOf('void trackFullscreen(')
 if($i -lt 0 -or $j -le $i){throw 'Missing fullscreen state transitions'}
 Set-Content edges.inc -Value $src.Substring($i,$j-$i) -Encoding utf8
 & .\test.cmd
 if($LASTEXITCODE){throw 'Fullscreen transition checks failed'}
} finally { Pop-Location }
