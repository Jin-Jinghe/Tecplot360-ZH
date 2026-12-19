#requires -Version 5.1
$ErrorActionPreference='Stop'
$root=Split-Path $PSScriptRoot
$code=[IO.File]::ReadAllText("$root\Install.ps1")
$tokens=$null
$errors=$null
$tree=[Management.Automation.Language.Parser]::ParseInput($code,[ref]$tokens,[ref]$errors)
if($errors){throw ($errors -join [Environment]::NewLine)}
foreach($name in 'Render-Macros','Select-Route'){
 $fn=$tree.Find({param($n) $n -is [Management.Automation.Language.FunctionDefinitionAst] -and $n.Name -eq $name},$true)
 if(!$fn){throw "Missing function $name"}
 . ([scriptblock]::Create($fn.Extent.Text))
}
$payload=Join-Path $root 'files'
$utf8=[Text.UTF8Encoding]::new($false,$true)
$ref='2025.2.0.81941'
$fromSource=$false
if((Select-Route $ref '5.15.2.0') -ne 'Bundled'){throw 'Bad exact route'}
foreach($version in '2025.2.0.16405','2025.2.0.81942','2024.1.0.12345'){
 if((Select-Route $version '5.15.2.0') -ne 'Source'){throw 'Bad build check'}
}
if((Select-Route $ref '6.5.0.0') -ne 'Source'){throw 'Bad Qt check'}
$fromSource=$true
if((Select-Route $ref '5.15.2.0') -ne 'Source'){throw 'Bad override'}
foreach($route in 'Source','Bundled'){
 $p=[pscustomobject]@{Route=$route}
 $dir='C:\Example Folder\'+[char]0x4e2d+[char]0x6587
 $m=Render-Macros $p $dir 'C:\Example Folder\tecplot.mcr'
 foreach($n in $m.Keys){
  if($m[$n] -match '@LANG@|@QUICK@|# KEY_' -or !$m[$n].StartsWith('#!MC')){throw $n}
 }
 foreach($n in 'Chinese.mcr','QuickPanel.mcr'){
  if(($m[$n] -match 'TecKeyList') -ne ($route -eq 'Bundled')){throw 'Wrong auxiliary plug-in'}
  if(!$m[$n].Contains($dir.Replace('\','/'))){throw 'Macro path missing'}
 }
 if(!$m['QuickPanel.mcr'].Contains("'TOGGLE'") -or !$m['Chinese.mcr'].Contains("'ZH'") -or !$m['English.mcr'].Contains("'EN'")){throw 'Missing command'}
}
$words=[Collections.Generic.HashSet[string]]::new([StringComparer]::Ordinal)
foreach($row in [IO.File]::ReadAllLines("$payload\zh.tsv",$utf8)){
 $pair=$row.Split([char]9)
 if($pair.Length -ne 2 -or !$pair[1].Trim() -or !$words.Add($pair[0])){throw 'Invalid dictionary'}
}
if($words.Count -lt 100){throw 'Missing dictionary'}
Write-Output "PASS - parser, routes, macros, $($words.Count) translations."
