$port = New-Object System.IO.Ports.SerialPort "COM7", 115200, "None", 8, "One"
$port.ReadTimeout = 4000
$port.DtrEnable = $false
$port.RtsEnable = $false
try {
    $port.Open()
    for ($i = 0; $i -lt 15; $i++) {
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
