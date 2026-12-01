param(
    [string]$Port = 'COM5',
    [int]$Seconds = 60
)

$ErrorActionPreference = 'Stop'
if ($Seconds -lt 5) {
    throw 'Seconds 至少为 5。'
}

$serial = New-Object System.IO.Ports.SerialPort($Port, 115200, 'None', 8, 'One')
$serial.DtrEnable = $false
$serial.RtsEnable = $false
$serial.ReadTimeout = 500
$serial.NewLine = "`n"

$sawHigh = $false
$sawLow = $false
$gestures = @{}
try {
    $serial.Open()
    Write-Host "正在监听 $Port，波特率 115200，共 $Seconds 秒。请等双眼进入待命，再摸触摸板。"
    Write-Host '先单次轻摸，再按住超过 1 秒，最后快速摸两次进入节奏游戏。'
    $timer = [System.Diagnostics.Stopwatch]::StartNew()
    while ($timer.Elapsed.TotalSeconds -lt $Seconds) {
        try {
            $line = $serial.ReadLine().Trim()
        } catch [System.TimeoutException] {
            continue
        }
        if ($line -match 'TuantuanTouch:') {
            Write-Host $line
            if ($line -match 'GPIO48 raw=1') { $sawHigh = $true }
            if ($line -match 'GPIO48 raw=0') { $sawLow = $true }
            if ($line -match 'gesture=(SHORT|LONG|DOUBLE)') {
                $name = $Matches[1]
                $gestures[$name] = $true
            }
        } elseif ($line -match 'TuantuanGame:|Guru Meditation Error|rst:0xc') {
            Write-Host $line
        }
    }
} finally {
    $serial.Close()
    $serial.Dispose()
}

Write-Host "结果：GPIO48 高电平=$sawHigh，低电平=$sawLow；手势=$($gestures.Keys -join ',')"
if (-not ($sawHigh -and $sawLow)) {
    Write-Host '若确实摸过但未见 raw=1/0，请测 TTP223 的 3V3/GND/IO，断电后查 G48 线和焊点。'
} elseif ($gestures.Count -eq 0) {
    Write-Host '电平已有变化；请等设备待命后重试手势，检查触摸板是否为瞬时高电平输出。'
}
