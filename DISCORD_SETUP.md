# Discord Rich Presence Setup for TheShode (WSL)

## The Issue
TheShode is running in WSL (Windows Subsystem for Linux) but Discord is running on Windows. They can't communicate directly through Linux IPC sockets, so Rich Presence doesn't work.

## Solutions

### Option 1: Windows Bridge Script (Recommended)

This creates a bridge that reads TheShode's status and forwards it to Windows Discord.

#### Setup Steps:

1. **Create Discord Application** (if not done):
   - Go to https://discord.com/developers/applications
   - Click "New Application" and name it "TheShode"
   - Copy the Application ID from "General Information"
   - Go to "Rich Presence" → "Art Assets"
   - Upload an image named `theshode_logo` (use the lauma.webp file)

2. **Update TheShode with your App ID**:
   ```bash
   # In WSL, edit the source file
   cd /home/matheocampanella/DELIV/TheShode
   nano src/DiscordRPC.cpp
   
   # Change line 18 from:
   const QString DiscordRPC::DISCORD_APP_ID = "1411997710227214338";
   # To your App ID:
   const QString DiscordRPC::DISCORD_APP_ID = "YOUR_APP_ID_HERE";
   
   # Rebuild
   cd build && make
   ```

3. **Choose Bridge Method**:

#### Method A: Node.js Bridge (Easier)
```cmd
# On Windows (Command Prompt or PowerShell), navigate to this folder
cd C:\Path\To\TheShode  # or wherever you can access this folder from Windows

# Install Node.js if not installed: https://nodejs.org/
npm install discord-rpc

# Run the bridge
node discord-bridge.js
```

#### Method B: PowerShell Bridge
```powershell
# On Windows PowerShell, navigate to this folder
cd C:\Path\To\TheShode

# Run the bridge (may need to allow script execution first)
Set-ExecutionPolicy -ExecutionPolicy RemoteSigned -Scope CurrentUser
.\discord-bridge.ps1
```

4. **Test**:
   - Keep the bridge running on Windows
   - Run TheShode in WSL: `./TheShode`
   - Open/edit files in TheShode
   - Check Discord - your status should update!

### Option 2: Native Linux Discord in WSL

Install Discord directly in WSL so it can use Linux IPC sockets.

```bash
# Install Discord in WSL using flatpak
sudo apt update
sudo apt install flatpak
flatpak remote-add --if-not-exists flathub https://flathub.org/repo/flathub.flatpakrepo
flatpak install flathub com.discordapp.Discord

# Or download the Linux .tar.gz from Discord and extract it

# Run Discord in WSL
flatpak run com.discordapp.Discord &

# Set environment variable and run TheShode
export THESHODE_WSL_MODE=native
cd /home/matheocampanella/DELIV/TheShode/build
./TheShode
```

## Troubleshooting

### Bridge Not Working
- Make sure Discord is running on Windows (not web version)
- Check that the status file exists: `ls -l /tmp/theshode_discord_status.json`
- Verify Windows can access WSL files: `\\wsl$\Ubuntu\tmp\theshode_discord_status.json`
- Check Node.js/PowerShell console for error messages

### Native Discord Not Working
- Check if Discord IPC socket exists: `ls -l /tmp/discord-ipc-*`
- Make sure Discord is running in WSL, not Windows
- Try: `export THESHODE_WSL_MODE=native` before running TheShode
- Check console output for "Connected to Discord!" message

### Rich Presence Not Appearing
- Verify your Discord App ID is correct in DiscordRPC.cpp
- Make sure the `theshode_logo` asset is uploaded in Discord Developer Portal
- Check Discord settings: User Settings → Activity Privacy → "Display current activity as a status message" is enabled
- Restart Discord if needed

## Environment Variables

- `THESHODE_WSL_MODE=simulate` (default) - Uses bridge/status file
- `THESHODE_WSL_MODE=native` - Forces native Linux Discord socket
- `THESHODE_WSL_MODE=bridge` - Same as simulate but clearer intent

## Files

- `discord-bridge.js` - Node.js bridge script
- `discord-bridge.ps1` - PowerShell bridge script  
- `package.json` - Node.js dependencies
- `/tmp/theshode_discord_status.json` - Status file created by TheShode

## Current Status

When you run TheShode now, you should see:
```
WSL Discord check: Found
Discord detected, attempting to connect...
Detected WSL environment, defaulting to simulation mode (set THESHODE_WSL_MODE=native to force)
WSL detected - using Windows Discord bridge
Discord status file created at: "/tmp/theshode_discord_status.json"
```

This means TheShode is correctly detecting WSL and creating the status file. Now you need to run one of the bridge scripts on Windows to forward this to Discord.
