param([string]$Keil=(Join-Path $env:LOCALAPPDATA 'Keil_v5/UV4/UV4.exe'))
$ErrorActionPreference='Stop'
$labRoot=Split-Path $PSScriptRoot -Parent
foreach($target in (Get-Content -LiteralPath (Join-Path $PSScriptRoot 'targets.json') -Raw | ConvertFrom-Json)) {
  $log=Join-Path $labRoot ('Keil5\Logs\'+$target+'.log')
  $proj=Join-Path $labRoot 'Keil5\Exp09_Interrupt.uvprojx'
  $proc=Start-Process -FilePath $Keil -ArgumentList @('-r',('"'+$proj+'"'),'-t',$target,'-o',('"'+$log+'"')) -Wait -PassThru -WindowStyle Hidden
  if($proc.ExitCode -ne 0 -or (Get-Content -LiteralPath $log -Raw) -notmatch '0 Error\(s\), 0 Warning\(s\)') {throw ('Build failed: '+$target)}
  Copy-Item -LiteralPath (Join-Path $labRoot ('Keil5\Objects\'+$target+'\'+$target+'.hex')) -Destination (Join-Path $labRoot ('HEX\'+$target+'.hex'))
  Write-Output ($target+' OK')
}
$simFirmware=@{
  'SIM_R6_EXTI'='exti9.hex';'SIM_R6_BUZZER'='buzz9.hex'
  'SIM_R6_TIM2_500ms'='tim50.hex';'SIM_R6_TIM2_1s'='tim1s.hex'
  'SIM_R6_TIM3_250ms'='tim25.hex'
}
foreach($target in $simFirmware.Keys) {
  Copy-Item -LiteralPath (Join-Path $labRoot ('HEX\'+$target+'.hex')) -Destination (Join-Path $labRoot ('Proteus\'+$simFirmware[$target]))
}
Write-Output 'Published HEX and Proteus firmware copies updated.'
