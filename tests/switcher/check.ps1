$ErrorActionPreference='Stop'
Set-Location $PSScriptRoot
$src=Get-Content ../../src/main.cpp -Raw
$sw=Get-Content ../../src/switcher.h -Raw
$keys=$src.Substring($src.IndexOf('LRESULT CALLBACK keys('))
$keys=$keys.Substring(0,$keys.IndexOf('// Windows waits'))
$enum=$src.Substring($src.IndexOf('void refreshWindows('))
$enum=$enum.Substring(0,$enum.IndexOf('void syncPanels('))
$sw=$sw.Substring(0,$sw.IndexOf('bool preview('))+"}"
$sw=$sw.Replace('#pragma once','')
Set-Content testparts.h -Value ($enum+$sw+$keys) -Encoding utf8
.\test.cmd
exit $LASTEXITCODE


