#!MC 1410
$!ExtendedCommand
  CommandProcessorID = 'extendmcr'
  Command = 'QUERY.ISADDONLOADED "Tecplot Chinese" ZhLoaded'
$!If "|ZhLoaded|" == "NO"
  $!LoadAddOn "@LANG@/language"
$!EndIf
# KEY_BEGIN
$!ExtendedCommand
  CommandProcessorID = 'extendmcr'
  Command = 'QUERY.ISADDONLOADED "Keyframe List Language" ZhKeyList'
$!If "|ZhKeyList|" == "NO"
  $!LoadAddOn "@LANG@/TecKeyList"
$!EndIf
$!RemoveVar |ZhKeyList|
# KEY_END
$!ExtendedCommand
  CommandProcessorID = 'TecplotChinese'
  Command = 'ZH'
$!RemoveVar |ZhLoaded|
