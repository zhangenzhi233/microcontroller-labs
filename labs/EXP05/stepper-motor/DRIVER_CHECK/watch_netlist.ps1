$ErrorActionPreference = 'Stop'
$taskCapture = 'C:\MCU_LAB\EXP05_STEPPER\DRIVER_CHECK\captured-stepper.sdf'
$taskWatcher = New-Object System.IO.FileSystemWatcher
$taskWatcher.Path = 'C:\Users\public-lab\AppData\Local\Temp'
$taskWatcher.Filter = 'LISA*.SDF'
$taskWatcher.NotifyFilter = [System.IO.NotifyFilters]::FileName -bor [System.IO.NotifyFilters]::LastWrite -bor [System.IO.NotifyFilters]::Size
$taskWatcher.EnableRaisingEvents = $true
$taskDeadline = [DateTime]::UtcNow.AddSeconds(100)
$taskLargest = 0
Write-Output 'Watching only Proteus LISA*.SDF temporary netlists for the exp05_stepper design.'
try {
    while ([DateTime]::UtcNow -lt $taskDeadline) {
        $taskChange = $taskWatcher.WaitForChanged([System.IO.WatcherChangeTypes]::Created -bor [System.IO.WatcherChangeTypes]::Changed, 10000)
        if ($taskChange.TimedOut) { continue }
        $taskPath = Join-Path $taskWatcher.Path $taskChange.Name
        try {
            $taskStream = [System.IO.File]::Open($taskPath, [System.IO.FileMode]::Open, [System.IO.FileAccess]::Read, ([System.IO.FileShare]::ReadWrite -bor [System.IO.FileShare]::Delete))
            try {
                $taskMemory = New-Object System.IO.MemoryStream
                $taskStream.CopyTo($taskMemory)
                $taskBytes = $taskMemory.ToArray()
                $taskText = [System.Text.Encoding]::ASCII.GetString($taskBytes)
                if ($taskText -match 'exp05_stepper' -and $taskBytes.Length -gt $taskLargest) {
                    [System.IO.File]::WriteAllBytes($taskCapture, $taskBytes)
                    $taskLargest = $taskBytes.Length
                    Write-Output ('Captured stepper netlist bytes: ' + $taskLargest)
                    if ($taskText -match '\*NETLIST,' -and $taskText -match 'U2_') {
                        Write-Output ('Captured: ' + $taskCapture)
                        break
                    }
                }
            } finally { $taskStream.Dispose() }
        } catch [System.IO.IOException] { continue }
    }
    if ($taskLargest -eq 0) { Write-Output 'No matching stepper netlist was captured during this bounded observation.' }
} finally { $taskWatcher.Dispose() }
