param([string]$OutputFile)
$ErrorActionPreference='Stop'
$main=[IO.File]::ReadAllText("$PSScriptRoot/../../src/main.cpp")
$start=$main.IndexOf('LRESULT CALLBACK keys(')
$end=$main.IndexOf('// Windows waits',$start)
$stub=[IO.File]::ReadAllText("$PSScriptRoot/keys.cpp")
[IO.File]::WriteAllText($OutputFile,$stub.Replace('// INSERT_HOOK',$main.Substring($start,$end-$start)))
