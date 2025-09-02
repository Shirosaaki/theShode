// Discord Rich Presence Bridge for TheShode (WSL -> Windows)
// Node.js version - requires 'npm install discord-rpc'
// Run: node discord-bridge.js

const DiscordRPC = require('discord-rpc');
const fs = require('fs');
const path = require('path');
const os = require('os');

const APP_ID = '1411997710227214338'; // Replace with your Discord App ID
const WSL_DISTRO = process.env.WSL_DISTRO || 'Debian';
const STATUS_FILE = `\\\\wsl$\\${WSL_DISTRO}\\tmp\\theshode_discord_status.json`;

console.log('🚀 TheShode Discord Bridge Starting...');
console.log(`📁 Monitoring: ${STATUS_FILE}`);
console.log(`🎮 Discord App ID: ${APP_ID}`);

// Initialize Discord RPC client
const rpc = new DiscordRPC.Client({ transport: 'ipc' });

let lastContent = '';
let isReady = false;
let appStartTime = new Date(); // Store the app start time

rpc.on('ready', () => {
    console.log('✅ Connected to Discord!');
    console.log(`👤 Logged in as ${rpc.user.username}#${rpc.user.discriminator}`);
    isReady = true;
    
    // Set initial presence
    updatePresence({
        details: 'Starting up...',
        state: 'Connecting to TheShode',
        application: 'TheShode'
    });
});

rpc.on('disconnected', () => {
    console.log('❌ Disconnected from Discord');
    isReady = false;
});

function updatePresence(status) {
    if (!isReady) return;
    
    const activity = {
        details: status.details || 'Using TheShode',
        state: status.state || 'Code Editor',
        startTimestamp: appStartTime, // Always use the app start time
        largeImageKey: 'theshode_logo',
        largeImageText: 'TheShode Code Editor',
        instance: false,
    };
    
    rpc.setActivity(activity).catch(err => {
        console.error('❌ Failed to set activity:', err.message);
    });
    
    console.log(`🔄 Updated: "${activity.details}" | "${activity.state}"`);
}

function monitorStatusFile() {
    try {
        if (fs.existsSync(STATUS_FILE)) {
            const content = fs.readFileSync(STATUS_FILE, 'utf8');
            
            if (content && content !== lastContent) {
                lastContent = content;
                const status = JSON.parse(content);
                
                console.log(`📝 Status change: ${status.details}`);
                updatePresence(status);
            }
        }
    } catch (error) {
        if (error.code !== 'ENOENT') {
            console.error('⚠️  Error reading status file:', error.message);
        }
    }
}

// Connect to Discord
rpc.login({ clientId: APP_ID }).catch(err => {
    console.error('❌ Failed to connect to Discord:', err.message);
    console.error('Make sure Discord is running and try again.');
    process.exit(1);
});

// Monitor the status file
console.log('👀 Monitoring status file...');
console.log('Press Ctrl+C to stop the bridge');

const interval = setInterval(monitorStatusFile, 2000); // Check every 2 seconds

// Graceful shutdown
process.on('SIGINT', () => {
    console.log('\n🛑 Shutting down bridge...');
    clearInterval(interval);
    if (isReady) {
        rpc.clearActivity();
        rpc.destroy();
    }
    process.exit(0);
});

// Handle unhandled errors
process.on('unhandledRejection', (error) => {
    console.error('❌ Unhandled promise rejection:', error.message);
});

process.on('uncaughtException', (error) => {
    console.error('❌ Uncaught exception:', error.message);
    process.exit(1);
});
