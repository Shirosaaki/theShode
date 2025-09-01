#!/bin/bash

# TheShode Discord Rich Presence Setup Script

echo "============================================"
echo "TheShode Discord Rich Presence Setup"
echo "============================================"
echo ""

# Check if Discord is running
echo "Checking if Discord is running..."

# Check if we're in WSL
if [ -n "$WSL_DISTRO_NAME" ]; then
    echo "WSL environment detected"
    
    # Check Windows Discord
    if cmd.exe /c "tasklist | findstr Discord" >/dev/null 2>&1; then
        echo "✓ Discord found running on Windows"
    else
        echo "✗ Discord not found on Windows"
        echo "  Please start Discord desktop app (not web version)"
    fi
else
    # Check Linux Discord
    if pgrep -f discord >/dev/null 2>&1; then
        echo "✓ Discord found running on Linux"
    else
        echo "✗ Discord not found on Linux"
        echo "  Please start Discord desktop app"
    fi
fi

echo ""
echo "Setup Instructions:"
echo "1. Go to https://discord.com/developers/applications"
echo "2. Click 'New Application'"
echo "3. Name it 'TheShode' or similar"
echo "4. Copy the Application ID from 'General Information'"
echo "5. In your project, edit src/DiscordRPC.cpp"
echo "6. Replace the DISCORD_APP_ID with your copied ID"
echo "7. Go to 'Rich Presence' → 'Art Assets' in Discord Developer Portal"
echo "8. Upload an image named 'theshode_logo' (minimum 512x512 px)"
echo "9. Rebuild TheShode: cd build && make"
echo "10. Run TheShode and check the console for Discord status"
echo ""
echo "Current status file location: /tmp/theshode_discord_status.json"
echo ""

# Check if status file exists
if [ -f "/tmp/theshode_discord_status.json" ]; then
    echo "Latest Discord status:"
    cat /tmp/theshode_discord_status.json | python3 -m json.tool 2>/dev/null || cat /tmp/theshode_discord_status.json
fi

echo ""
echo "For WSL users:"
echo "- Discord Rich Presence requires the Windows Discord app"
echo "- The status is logged to console and a JSON file"
echo "- You may need to create a bridge between WSL and Windows Discord"
echo ""
