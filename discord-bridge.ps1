# Discord Rich Presence Bridge for TheShode (WSL -> Windows)
# This script reads the status file from WSL and forwards it to Windows Discord
# Run this script on Windows PowerShell while TheShode is running in WSL

param(
    [string]$WslDistro = "Ubuntu",
    [string]$AppId = "1411997710227214338"
)

Write-Host "TheShode Discord Bridge Starting..." -ForegroundColor Green
Write-Host "Monitoring WSL distro: $WslDistro" -ForegroundColor Yellow
Write-Host "Discord App ID: $AppId" -ForegroundColor Yellow

# Function to send Discord RPC command
function Send-DiscordRPC {
    param(
        [string]$Command,
        [hashtable]$Data
    )
    
    try {
        # Try to connect to Discord IPC pipe
        $pipeName = "\\.\pipe\discord-ipc-0"
        $pipe = New-Object System.IO.Pipes.NamedPipeClientStream(".", "discord-ipc-0", [System.IO.Pipes.PipeDirection]::InOut)
        
        # Timeout after 3 seconds
        $pipe.Connect(3000)
        
        if ($pipe.IsConnected) {
            # Create command object
            $cmdObject = @{
                cmd = $Command
                nonce = [System.DateTimeOffset]::UtcNow.ToUnixTimeMilliseconds()
                args = $Data
            }
            
            # Convert to JSON and bytes
            $json = $cmdObject | ConvertTo-Json -Compress
            $jsonBytes = [System.Text.Encoding]::UTF8.GetBytes($json)
            
            # Create IPC frame: [opcode:4][length:4][data]
            $opcode = [byte[]]@(1, 0, 0, 0)  # Frame opcode
            $length = [System.BitConverter]::GetBytes([uint32]$jsonBytes.Length)
            
            # Send frame
            $pipe.Write($opcode, 0, 4)
            $pipe.Write($length, 0, 4)
            $pipe.Write($jsonBytes, 0, $jsonBytes.Length)
            $pipe.Flush()
            
            Write-Host "Sent to Discord: $Command" -ForegroundColor Green
        }
        
        $pipe.Close()
        $pipe.Dispose()
    }
    catch {
        Write-Host "Discord connection failed: $($_.Exception.Message)" -ForegroundColor Red
        return $false
    }
    return $true
}

# Function to send handshake
function Send-Handshake {
    try {
        $pipeName = "\\.\pipe\discord-ipc-0"
        $pipe = New-Object System.IO.Pipes.NamedPipeClientStream(".", "discord-ipc-0", [System.IO.Pipes.PipeDirection]::InOut)
        $pipe.Connect(3000)
        
        if ($pipe.IsConnected) {
            $handshake = @{
                v = 1
                client_id = $AppId
            }
            
            $json = $handshake | ConvertTo-Json -Compress
            $jsonBytes = [System.Text.Encoding]::UTF8.GetBytes($json)
            
            # Handshake uses opcode 0
            $opcode = [byte[]]@(0, 0, 0, 0)
            $length = [System.BitConverter]::GetBytes([uint32]$jsonBytes.Length)
            
            $pipe.Write($opcode, 0, 4)
            $pipe.Write($length, 0, 4)
            $pipe.Write($jsonBytes, 0, $jsonBytes.Length)
            $pipe.Flush()
            
            Write-Host "Handshake sent to Discord" -ForegroundColor Green
        }
        
        $pipe.Close()
        $pipe.Dispose()
        return $true
    }
    catch {
        Write-Host "Handshake failed: $($_.Exception.Message)" -ForegroundColor Red
        return $false
    }
}

# Main monitoring loop
$statusFilePath = "\\wsl$\$WslDistro\tmp\theshode_discord_status.json"
$lastContent = ""
$handshakeSent = $false

Write-Host "Monitoring: $statusFilePath" -ForegroundColor Cyan
Write-Host "Press Ctrl+C to stop the bridge" -ForegroundColor Yellow

while ($true) {
    try {
        if (Test-Path $statusFilePath) {
            $content = Get-Content $statusFilePath -Raw -ErrorAction SilentlyContinue
            
            if ($content -and $content -ne $lastContent) {
                $lastContent = $content
                $status = $content | ConvertFrom-Json
                
                Write-Host "Status update detected: $($status.details)" -ForegroundColor Cyan
                
                # Send handshake if not done yet
                if (-not $handshakeSent) {
                    if (Send-Handshake) {
                        $handshakeSent = $true
                        Start-Sleep -Milliseconds 1000  # Wait a bit after handshake
                    }
                }
                
                # Send activity update
                if ($handshakeSent) {
                    $activityData = @{
                        pid = $status.pid
                        activity = @{
                            details = $status.details
                            state = $status.state
                            timestamps = @{
                                start = [System.DateTimeOffset]::Parse($status.timestamp).ToUnixTimeSeconds()
                            }
                            assets = @{
                                large_image = "theshode_logo"
                                large_text = "TheShode Code Editor"
                            }
                        }
                    }
                    
                    Send-DiscordRPC -Command "SET_ACTIVITY" -Data $activityData
                }
            }
        } else {
            if ($handshakeSent) {
                Write-Host "Status file disappeared, resetting connection..." -ForegroundColor Yellow
                $handshakeSent = $false
            }
        }
    }
    catch {
        Write-Host "Error reading status file: $($_.Exception.Message)" -ForegroundColor Red
    }
    
    Start-Sleep -Milliseconds 2000  # Check every 2 seconds
}
