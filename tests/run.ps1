[CmdletBinding()]
param([switch]$Interactive)
$ErrorActionPreference='Stop'
$checks=@('stockbar/test.cmd','hub/test.cmd','displaydesktop/test.cmd','layout/test.cmd','timer/test.ps1','audio/test.cmd','media/test.cmd','switcher/check.ps1',
          'taskaction/check.ps1','edge/test.cmd','coverage/check.ps1',
          'startup/test.cmd','filepins/check.ps1','search/test.cmd','preview/check.ps1','customtheme/test.cmd','language/test.cmd','dockidentity/check.ps1')
if($Interactive){$checks+='activation/check.ps1'}
foreach($check in $checks){
 Write-Host "[$check]"
 $path=Join-Path $PSScriptRoot $check
 if($path.EndsWith('.ps1')){& pwsh -NoProfile -File $path}
 else {& $path}
 if($LASTEXITCODE -ne 0){throw "Failed $check (exit $LASTEXITCODE)"}
}
Write-Host "Passed $($checks.Count) checks."
