$port = New-Object System.IO.Ports.SerialPort "COM7", 115200, "None", 8, "One"
$port.ReadTimeout = 8000
try {
    $port.Open()
    $port.DtrEnable = $false
    $port.RtsEnable = $true
    Start-Sleep -Milliseconds 150
    $port.RtsEnable = $false
    Start-Sleep -Milliseconds 100
    for ($i = 0; $i -lt 40; $i++) {
        try {
            $line = $port.ReadLine()
            Write-Output $line
        } catch [System.TimeoutException] {
            Write-Output "[TIMEOUT]"
            break
        }
    }
} catch {
    Write-Output "Error: $_"
} finally {
    if ($port.IsOpen) { $port.Close() }
}
