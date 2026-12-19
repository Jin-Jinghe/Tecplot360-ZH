#!MC 1410
$!ExtendedCommand
  CommandProcessorID = 'extendmcr'
  Command = 'QUERY.ISADDONLOADED "Tecplot Chinese" ZhLoaded'
$!If "|ZhLoaded|" == "YES"
$!ExtendedCommand
  CommandProcessorID = 'TecplotChinese'
  Command = 'EN'
$!EndIf
$!RemoveVar |ZhLoaded|
