param(
    [string]$Port = "COM5",
    [string]$OutputDirectory = "D:\ZGCA\MSE-R"
)

$backupName = "esp32s3-44bd8d7a947c-20261201-before-touch"
$chunkSize = 0x100000
$partsDirectory = Join-Path $OutputDirectory "$backupName-parts"
$backupPath = Join-Path $OutputDirectory "$backupName.bin"
$seedPath = Join-Path $OutputDirectory "esp32s3-44bd8d7a947c-chunk00-after-cable.bin"
$env:UV_INDEX_URL = "https://mirrors.aliyun.com/pypi/simple/"

New-Item -ItemType Directory -Force -Path $partsDirectory | Out-Null
$firstPart = Join-Path $partsDirectory "part-00.bin"
if (-not (Test-Path $firstPart) -and (Test-Path $seedPath) -and
    (Get-Item $seedPath).Length -eq $chunkSize) {
    Copy-Item $seedPath $firstPart
}

for ($index = 0; $index -lt 16; $index++) {
    $part = Join-Path $partsDirectory ("part-{0:D2}.bin" -f $index)
    if ((Test-Path $part) -and (Get-Item $part).Length -eq $chunkSize) {
        Write-Output ("Chunk {0}/16 already complete" -f ($index + 1))
        continue
    }

    $offset = "0x{0:X}" -f ($index * $chunkSize)
    $complete = $false
    for ($attempt = 1; $attempt -le 3; $attempt++) {
        $log = Join-Path $partsDirectory ("part-{0:D2}-attempt-{1}.log" -f $index, $attempt)
        Write-Output ("Reading chunk {0}/16 from {1}, attempt {2}" -f ($index + 1), $offset, $attempt)
        & uv tool run --python 3.12 --from esptool==5.7.0 esptool `
            --chip esp32s3 --port $Port --baud 460800 `
            read-flash --no-progress $offset 0x100000 $part *> $log
        if ($LASTEXITCODE -eq 0 -and (Test-Path $part) -and
            (Get-Item $part).Length -eq $chunkSize) {
            $complete = $true
            Write-Output ("Chunk {0}/16 complete" -f ($index + 1))
            break
        }
        Get-Content $log -Tail 4
    }
    if (-not $complete) {
        throw "Failed to back up chunk $index after three attempts"
    }
}

if (Test-Path $backupPath) {
    throw "Backup file already exists: $backupPath"
}
$output = [System.IO.File]::Create($backupPath)
try {
    for ($index = 0; $index -lt 16; $index++) {
        $part = Join-Path $partsDirectory ("part-{0:D2}.bin" -f $index)
        $inputStream = [System.IO.File]::OpenRead($part)
        try {
            $inputStream.CopyTo($output)
        } finally {
            $inputStream.Dispose()
        }
    }
} finally {
    $output.Dispose()
}

if ((Get-Item $backupPath).Length -ne 0x1000000) {
    throw "Combined backup is not 16 MiB: $backupPath"
}
Get-FileHash -Algorithm SHA256 $backupPath | Format-List Path,Hash
