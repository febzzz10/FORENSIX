param(
    [Parameter(Mandatory=$true)][string]$DriveLetter,
    [Parameter(Mandatory=$true)][string]$OutputPath,
    [Parameter(Mandatory=$true)][string]$LogPath
)

$ErrorActionPreference = "Stop"
$dl = $DriveLetter.Trim().TrimEnd(':').ToUpper()

function Write-Log($msg) {
    $msg | Out-File -FilePath $LogPath -Append -Encoding ASCII
}

"" | Set-Content -Path $LogPath -Encoding ASCII

if ($dl -notmatch '^[D-Z]$') {
    Write-Log "[ERROR] Drive letter '$dl' is not allowed (must be removable D-Z)."
    exit 1
}

$vol = Get-Volume -DriveLetter $dl -ErrorAction SilentlyContinue
if ($null -eq $vol) {
    Write-Log "[ERROR] Drive ${dl}: is not connected."
    exit 1
}

if ($vol.DriveType -ne 'Removable') {
    Write-Log "[ERROR] Drive ${dl}: is '$($vol.DriveType)', not a Removable USB drive. Refusing for safety."
    exit 1
}

if ($vol.Size -gt 134217728) {
    Write-Log "[ERROR] Drive ${dl}: is $($vol.Size) bytes (> 128 MB GUI cap). Use a 16-64 MB FAT16 partition."
    exit 1
}

Write-Log "Acquiring read-only raw image from \\.\${dl}: ($($vol.FileSystemLabel), $($vol.FileSystem), $($vol.Size) bytes)..."

$src = [System.IO.File]::Open("\\.\${dl}:", [System.IO.FileMode]::Open, [System.IO.FileAccess]::Read, [System.IO.FileShare]::ReadWrite)
$dst = [System.IO.File]::Create($OutputPath)
try {
    $buf = New-Object byte[] 65536
    $total = 0L
    while (($n = $src.Read($buf, 0, $buf.Length)) -gt 0) {
        $dst.Write($buf, 0, $n)
        $total += $n
    }
    Write-Log "SUCCESS: Wrote $total bytes to $OutputPath"
} finally {
    $dst.Close()
    $src.Close()
}
exit 0
