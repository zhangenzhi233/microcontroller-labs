param([string]$Keil="$env:LOCALAPPDATA\Keil_v5\UV4\UV4.exe")
$ErrorActionPreference='Stop'
$lab = Split-Path $PSScriptRoot -Parent
$project = (Get-ChildItem -LiteralPath (Join-Path $lab 'Keil5') -Filter '*.uvprojx' | Select-Object -First 1).FullName
foreach ($target in (Get-Content -Raw -LiteralPath (Join-Path $PSScriptRoot 'targets.json') | ConvertFrom-Json)) {
    $log = Join-Path $lab "Keil5\Logs\$target.log"
    $proc = Start-Process -FilePath $Keil -ArgumentList @('-r',('"'+$project+'"'),'-t',$target,'-o',('"'+$log+'"')) -Wait -PassThru -WindowStyle Hidden
    if ($proc.ExitCode -ne 0 -or (Get-Content -Raw -LiteralPath $log) -notmatch '0 Error\(s\), 0 Warning\(s\)') {Get-Content -Tail 36 -LiteralPath $log; throw "Rebuild failed: $target"}
    Copy-Item -LiteralPath (Join-Path $lab "Keil5\Objects\$target\$target.hex") -Destination (Join-Path $lab "HEX\$target.hex")
    $modelFirmware = @{'SIM_R6_USART1'='uart0.hex';'BOARD_C8_USART3'='uart3.hex';'SIM_R6_TEMP'='temp1.hex';'SIM_R6_IR'='necir.hex'}[$target]
    if($modelFirmware){Copy-Item -LiteralPath (Join-Path $lab "HEX\$target.hex") -Destination (Join-Path $lab ("Proteus\"+$modelFirmware))}
    Write-Output "$target : 0 errors, 0 warnings"
}
