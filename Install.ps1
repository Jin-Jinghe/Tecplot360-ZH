#requires -Version 5.1
[CmdletBinding()]
param(
 [ValidateSet('Check','Preview','Stage','Install')][string]$Mode='Check',
 [string]$Root, [string]$Qt, [string]$QuickMacro, [switch]$FromSource
)
$ErrorActionPreference='Stop'
$utf8=[Text.UTF8Encoding]::new($false,$true)
$base=$PSScriptRoot
$payload=Join-Path $base 'files'
$ref='2025.2.0.81941'
function Assert-X64([string]$file){
 if(![IO.File]::Exists($file)){throw "缺少 $file"}
 $r=[IO.BinaryReader]::new([IO.File]::OpenRead($file))
 try{
  if($r.ReadUInt16() -ne 0x5a4d){throw "非 Windows 文件 $file"}
  $r.BaseStream.Position=60
  $r.BaseStream.Position=$r.ReadInt32()
  if($r.ReadUInt32() -ne 0x4550 -or $r.ReadUInt16() -ne 0x8664){throw "只支持 Windows x64，已停止。$file"}
 }finally{$r.Dispose()}
}
function Get-Build([string]$file){
 $v=[Diagnostics.FileVersionInfo]::GetVersionInfo($file)
 if($v.FileVersion -match '^\s*(\d+\.\d+\.\d+\.\d+)\s*$'){return $Matches[1]}
 if($file -like '*tec360.exe'){throw "无法从文件版本字符串获取完整构建号 $file"}
 return "$($v.FileMajorPart).$($v.FileMinorPart).$($v.FileBuildPart).$($v.FilePrivatePart)"
}
function Find-Tecplot {
 $list=@()
 foreach($dir in @($env:ProgramW6432,$env:ProgramFiles,"$env:LOCALAPPDATA\Programs")){
  if($dir){$list+=@(Get-ChildItem -LiteralPath "$dir\Tecplot" -Directory -ErrorAction SilentlyContinue | ForEach-Object FullName)}
 }
 foreach($reg in @('HKLM:\SOFTWARE\Microsoft\Windows\CurrentVersion\Uninstall\*','HKCU:\SOFTWARE\Microsoft\Windows\CurrentVersion\Uninstall\*','HKLM:\SOFTWARE\WOW6432Node\Microsoft\Windows\CurrentVersion\Uninstall\*')){
  foreach($item in (Get-ItemProperty -Path $reg -ErrorAction SilentlyContinue | Where-Object DisplayName -like '*Tecplot*360*')){
   if($item.InstallLocation){$list+=$item.InstallLocation.Trim('"')}
   if($item.DisplayIcon -match '^"?(.+)\\bin\\tec360\.exe'){ $list+=$Matches[1] }
  }
 }
 foreach($file in @((Get-Process tec360 -ErrorAction SilentlyContinue | ForEach-Object Path),(Get-Command tec360.exe -ErrorAction SilentlyContinue | ForEach-Object Source))){
  foreach($exe in $file){if($exe){$list+=[IO.Path]::GetDirectoryName([IO.Path]::GetDirectoryName($exe))}}
 }
 $list | Where-Object {$_ -and [IO.File]::Exists("$_\bin\tec360.exe")} | ForEach-Object {[IO.Path]::GetFullPath($_).TrimEnd('\')} | Sort-Object -Unique
}
function Select-Route([string]$ver,[string]$qv){
 if(!$FromSource -and $ver -eq $ref -and $qv -eq '5.15.2.0'){return 'Bundled'}
 return 'Source'
}
function Get-Plan([string]$dir){
 $exe="$dir\bin\tec360.exe"
 $bin="$dir\bin"
 Assert-X64 $exe
 $ver=Get-Build $exe
 if($ver -eq '0.0.0.0' -or [Diagnostics.FileVersionInfo]::GetVersionInfo($exe).ProductName -notmatch 'Tecplot.*360'){throw "无法识别 Tecplot 360 版本 $dir"}
 foreach($f in 'tpsdkbase','tecutilscript_extendmcr'){Assert-X64 "$bin\$f.dll"}
 foreach($f in 'tecplot.mcr','tecplot.add'){if(![IO.File]::Exists("$dir\$f")){throw "缺少 $dir\$f"}}
 if(!([IO.File]::ReadAllText("$dir\tecplot.add") -match '(?im)^\s*\$!LoadAddon\s+"(?:[^"]*[/\\])?tecutilscript_extendmcr(?:\.dll)?"')){throw '请核实 extendmcr 扩展是否已启用。'}
 $families=@(5,6 | Where-Object {[IO.File]::Exists("$bin\Qt$($_)Widgets.dll")})
 if($families.Count -ne 1){throw '无法唯一识别 Qt Widgets 主版本，需单独移植。'}
 $n=$families[0]
 $qv=Get-Build "$bin\Qt$($n)Core.dll"
 foreach($m in 'Core','Gui','Widgets'){
  $f="$bin\Qt$n$m.dll"
  Assert-X64 $f
  if((Get-Build $f) -ne $qv){throw 'Qt 组件版本不一致。'}
 }
 if(([version]$qv).Major -ne $n -or ([version]$qv) -lt [version]'5.12.0'){throw "不支持 Qt $qv"}
 $kind=Select-Route $ver $qv
 if($kind -eq 'Bundled'){Assert-X64 "$bin\tp360addonuiaction.dll"}
 [pscustomobject]@{Root=$dir;Tecplot=$ver;Qt=$qv;Route=$kind;ADK=([IO.File]::Exists("$dir\include\TecUtil.h") -and [IO.File]::Exists("$dir\lib\tpsdkbase.lib"))}
}
function Get-QtSdk($p){
 $v=([version]$p.Qt).ToString(3)
 $major=([version]$p.Qt).Major
 $dirs=@($Qt)
 if(!$Qt){
  $dirs+=@($env:QTDIR,$env:Qt5_DIR,$env:Qt6_DIR)
  foreach($disk in (Get-PSDrive -PSProvider FileSystem | Where-Object {$_.Root -match '^[A-Z]:\\$' -and !$_.DisplayRoot})){
   $dirs+=@(Get-ChildItem -Path "$($disk.Root)Qt\$v\msvc*_64" -Directory -ErrorAction SilentlyContinue | ForEach-Object FullName)
  }
  $dirs+=@(Get-Command qmake.exe -All -ErrorAction SilentlyContinue | ForEach-Object {Split-Path (Split-Path $_.Source)})
 }
 foreach($d in $dirs){
  if(!$d){continue}
  if($d -match '\\lib\\cmake\\Qt[56]$'){$d=Split-Path (Split-Path (Split-Path $d))}
  if(![IO.File]::Exists("$d\include\QtWidgets\QApplication")){continue}
  $ok=$true
  foreach($m in 'Core','Gui','Widgets'){
   $f="$d\bin\Qt$major$m.dll"
   if(![IO.File]::Exists("$d\lib\Qt$major$m.lib") -or ![IO.File]::Exists($f) -or (Get-Build $f) -ne $p.Qt){$ok=$false;break}
   Assert-X64 $f
  }
  if($ok){return [IO.Path]::GetFullPath($d)}
 }
 throw "需匹配 Qt $v 的 MSVC x64 开发包。可用 -Qt 指向含 include、bin、lib 的目录。"
}
function Build-Plugin($p,[string]$out){
 if(!$p.ADK){throw '缺少目标 Tecplot ADK 头文件或 tpsdkbase.lib。'}
 $sdk=Get-QtSdk $p
 $dir=$p.Root
 $major=([version]$p.Qt).Major
 $dev=''
 if($env:VSCMD_ARG_TGT_ARCH -ne 'x64' -or !(Get-Command cl.exe -ErrorAction SilentlyContinue)){
  $vs=Join-Path ([Environment]::GetFolderPath('ProgramFilesX86')) 'Microsoft Visual Studio\Installer\vswhere.exe'
  if(Test-Path -LiteralPath $vs){$dev=(& $vs -latest -products '*' -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath)}
  if(!$dev -or ![IO.File]::Exists("$dev\Common7\Tools\VsDevCmd.bat")){throw '需安装 Visual Studio C++ x64 生成工具及 Windows SDK，或从 x64 开发者命令行运行。'}
 }
 $work=Join-Path ([IO.Path]::GetTempPath()) ('TecZH-build-'+[guid]::NewGuid().ToString('N'))
 [void][IO.Directory]::CreateDirectory($work)
 Write-Host "编译工作目录 $work"
 $flags=@('/nologo','/LD','/MD','/EHsc','/O2','/utf-8','/std:c++17','/permissive-','/Zc:__cplusplus','/DMSWIN','/DNOMINMAX','/DQT_NO_KEYWORDS','/DQT_NO_DEBUG',('/I"'+$dir+'\include"'),('/I"'+$sdk+'\include"'))
 foreach($m in 'Core','Gui','Widgets'){$flags+='/I"'+$sdk+'\include\Qt'+$m+'"'}
 $flags+=@(('"' + $base + '\src\portable.cpp"'),'/link','/MACHINE:X64','/OUT:language.dll',('"'+$dir+'\lib\tpsdkbase.lib"'))
 foreach($m in 'Core','Gui','Widgets'){$flags+='"'+$sdk+'\lib\Qt'+$major+$m+'.lib"'}
 [IO.File]::WriteAllLines("$work\build.rsp",[string[]]$flags,[Text.Encoding]::Unicode)
 Push-Location -LiteralPath $work
 try{
  if($dev){
   $prevDev=$env:TPZH_DEV
   $env:TPZH_DEV="$dev\Common7\Tools\VsDevCmd.bat"
   try{& "$env:SystemRoot\System32\cmd.exe" /d /c 'call "%TPZH_DEV%" -arch=x64 -host_arch=x64 && cl.exe @build.rsp' | Out-Host; $result=$LASTEXITCODE}
   finally{$env:TPZH_DEV=$prevDev}
  }else{& cl.exe '@build.rsp' | Out-Host; $result=$LASTEXITCODE}
  if($result -ne 0){throw '适配编译失败，未发布快捷方式。请据编译信息核对目标 SDK。'}
  Assert-X64 "$work\language.dll"
  [IO.File]::Copy("$work\language.dll","$out\language.dll",$false)
 }finally{Pop-Location}
}
function Render-Macros($p,$dest,$quick){
 $macros=@{}
 foreach($f in 'Chinese.mcr','English.mcr','QuickPanel.mcr'){
  $s=[IO.File]::ReadAllText("$payload\$f",$utf8)
  if($p.Route -eq 'Source'){
   $s=[regex]::Replace($s,'(?ms)^# KEY_BEGIN\r?\n.*?^# KEY_END\r?\n','')
   if($s.Contains('TecKeyList')){throw '适配版不得加载旧版辅助插件。'}
  }
  $s=[regex]::Replace($s,'(?m)^# KEY_(BEGIN|END)\r?\n','')
  $macros[$f]=$s.Replace('@LANG@',$dest.Replace('\','/')).Replace('@QUICK@',$quick.Replace('\','/'))
 }
 return $macros
}
if(!$Root){
 $roots=@(Find-Tecplot)
 if(!$roots.Count){throw '未找到 Tecplot 360。请通过 -Root 指向含 bin\tec360.exe 的安装目录。'}
 if($roots.Count -gt 1 -and $Mode -ne 'Check'){throw "发现多个安装，请用 -Root 指定其中一个。$($roots -join ' | ')"}
}else{
 $roots=@((Get-Item -LiteralPath $Root).FullName.TrimEnd('\'))
}
foreach($dir in $roots){
 try{$plan=Get-Plan $dir}catch{if($roots.Count -gt 1){Write-Warning "$dir $_";continue};throw}
 $plan
 if($Mode -eq 'Check'){continue}
 $ver=$plan.Tecplot
 $type=$plan.Route
 $dest=Join-Path ([Environment]::GetFolderPath('LocalApplicationData')) "Tecplot360-ZH\$ver-$type"
 $link=Join-Path ([Environment]::GetFolderPath('DesktopDirectory')) "Tecplot 360 $ver 中文版 ($type).lnk"
 $quick="$dir\tecplot.mcr"
 if($QuickMacro){$quick=(Get-Item -LiteralPath $QuickMacro).FullName}
 if(($quick+$dest+$dir) -match '[|"\r\n]'){throw '路径包含宏保留字符。'}
 if([IO.File]::ReadAllText($quick) -match 'TecplotChinese|中文 / English|TP360ZH'){throw '快捷宏已有汉化入口，不能重复加载。'}
 $macros=Render-Macros $plan $dest $quick
 $argsText='-qm "'+$dest+'\QuickPanel.mcr" -p "'+$dest+'\Chinese.mcr"'
 $exe="$dir\bin\tec360.exe"
 if($Mode -eq 'Preview'){
  [pscustomobject]@{Destination=$dest;Shortcut=$link;Exe=$exe;Arguments=$argsText;Panel=$macros['QuickPanel.mcr'];Startup=$macros['Chinese.mcr'];English=$macros['English.mcr']}
  continue
 }
 if(![IO.File]::Exists("$base\SHA256SUMS.txt")){throw '请从 Releases 下载 Tecplot360-ZH-Agent.zip，或先从源码构建并打包。'}
 if(Get-Process tec360 -ErrorAction SilentlyContinue){throw '请保存工作并退出 Tecplot 后再安装。'}
 foreach($f in 'zh.tsv','我的翻译.txt','Chinese.mcr','English.mcr','QuickPanel.mcr','language.dll','TecKeyList.dll'){
  $h=(Get-FileHash -LiteralPath "$payload\$f" -Algorithm SHA256).Hash
  if(!([IO.File]::ReadAllLines("$base\SHA256SUMS.txt") -ccontains "$h  files/$f")){throw "校验失败 $f"}
 }
 foreach($path in @((Split-Path $dest),$dest,$link)){
  if((Test-Path -LiteralPath $path) -and ((Get-Item -Force -LiteralPath $path).Attributes -band [IO.FileAttributes]::ReparsePoint)){throw "拒绝写入链接 $path"}
 }
 if(Test-Path -LiteralPath $link){throw "同名快捷方式已存在，未覆盖。请检查现有安装。$link"}
 if(!(Test-Path -LiteralPath $dest)){
  if($type -eq 'Source'){
   if(!$plan.ADK){throw '目标版本缺少 Tecplot ADK，请先核对 include 和 lib。'}
   $null=Get-QtSdk $plan
  }
  $stage=$dest+'.stage-'+[guid]::NewGuid().ToString('N')
  [void][IO.Directory]::CreateDirectory($stage)
  try{
   if($type -eq 'Source'){Build-Plugin $plan $stage}
   else{foreach($f in 'language.dll','TecKeyList.dll'){[IO.File]::Copy("$payload\$f","$stage\$f",$false)}}
   foreach($f in 'zh.tsv','我的翻译.txt'){[IO.File]::Copy("$payload\$f","$stage\$f",$false)}
   foreach($f in $macros.Keys){[IO.File]::WriteAllText("$stage\$f",$macros[$f],$utf8)}
   $state=@{root=$dir;route=$type;version=$ver;qt=$plan.Qt;quick=$quick;hashes=@{}}
   foreach($file in (Get-ChildItem -LiteralPath $stage -File)){
    if($file.Name -ne '我的翻译.txt'){$state.hashes[$file.Name]=(Get-FileHash -LiteralPath $file.FullName).Hash}
   }
   [IO.File]::WriteAllText("$stage\install.json",($state | ConvertTo-Json -Depth 4),$utf8)
   [IO.Directory]::Move($stage,$dest)
  }catch{throw "准备未完成，未创建快捷方式。$stage  $($_.Exception.Message)"}
 }
 $state=([IO.File]::ReadAllText("$dest\install.json",$utf8) | ConvertFrom-Json)
 if($state.root -ne $dir -or $state.quick -ne $quick -or $state.qt -ne $plan.Qt -or $state.version -ne $ver -or $state.route -ne $type){throw '现有目录与目标不匹配，未覆盖。'}
 $names=@('language.dll','zh.tsv','Chinese.mcr','English.mcr','QuickPanel.mcr')
 if($type -eq 'Bundled'){$names+='TecKeyList.dll'}
 foreach($f in $names){
  $hash=(Get-FileHash -LiteralPath "$dest\$f").Hash
  if($state.hashes.$f -ne $hash){throw "安装文件发生变化 $f"}
  if($macros.ContainsKey($f)){if([IO.File]::ReadAllText("$dest\$f",$utf8) -cne $macros[$f]){throw "宏不一致 $f"}}
  elseif($f -ne 'language.dll' -or $type -eq 'Bundled'){if($hash -ne (Get-FileHash -LiteralPath "$payload\$f").Hash){throw "文件不符 $f"}}
 }
 Write-Output ([pscustomobject]@{Destination=$dest;Exe=$exe;Arguments=$argsText})
 if($Mode -eq 'Stage'){continue}
 $shell=New-Object -ComObject WScript.Shell
 $item=$shell.CreateShortcut($link)
 $item.TargetPath=$exe
 $item.WorkingDirectory=$dir
 $item.Arguments=$argsText
 $item.Description="Tecplot 360 中文版 $ver / $type"
 $item.IconLocation="$exe,0"
 $item.Save()
 $check=$shell.CreateShortcut($link)
 if($check.TargetPath -ne $exe -or $check.Arguments -cne $argsText){throw "快捷方式核验失败 $link"}
 Write-Output "已建立快捷方式，仍需启动验证。$link"
}
