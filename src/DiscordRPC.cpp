#include "DiscordRPC.h"
#include <QJsonDocument>
#include <QJsonObject>
#include <QDir>
#include <QStandardPaths>
#include <QDebug>
#include <QFileInfo>
#include <QCoreApplication>
#include <QLocalSocket>
#include <QTimer>
#include <QByteArray>
#include <QtEndian>
#include <QFile>
#include <QProcess>

// Discord application ID - You need to create your own at https://discord.com/developers/applications
// This is a placeholder - replace with your actual Discord App ID
const QString DiscordRPC::DISCORD_APP_ID = "1411997710227214338"; // Replace with your actual Discord App ID

DiscordRPC::DiscordRPC(QObject *parent)
    : QObject(parent)
    , m_updateTimer(new QTimer(this))
    , m_reconnectTimer(new QTimer(this))
    , m_socket(nullptr)
    , m_startTime(QDateTime::currentDateTime())
    , m_initialized(false)
    , m_connected(false)
    , m_activitySet(false)
    , m_handshakeSent(false)
    , m_wslMode(false)
    , m_readyReceived(false)
    , m_reconnectAttempts(0)
{
    setupTimer();
}

DiscordRPC::~DiscordRPC()
{
    shutdown();
}

void DiscordRPC::setupTimer()
{
    m_updateTimer->setSingleShot(false);
    m_updateTimer->setInterval(15000); // Update every 15 seconds
    connect(m_updateTimer, &QTimer::timeout, this, &DiscordRPC::updatePresence);
    
    m_reconnectTimer->setSingleShot(true);
    m_reconnectTimer->setInterval(5000); // Reconnect after 5 seconds
    connect(m_reconnectTimer, &QTimer::timeout, this, &DiscordRPC::connectToDiscord);
}

void DiscordRPC::initialize()
{
    if (m_initialized) {
        return;
    }

    m_initialized = true;
    m_startTime = QDateTime::currentDateTime();
    
    // Check if Discord is running first
    if (!isDiscordRunning()) {
        qDebug() << "Discord is not running. Rich Presence will not work.";
        qDebug() << "Please start Discord and restart TheShode for Rich Presence to work.";
        return;
    }
    
    qDebug() << "Discord detected, attempting to connect...";
    
    // Try to connect to Discord
    connectToDiscord();
    
    qDebug() << "Discord RPC initialization started";
}

bool DiscordRPC::isDiscordRunning()
{
    // Check if Discord process is running
    QProcess process;
    
    // For WSL, check Windows processes
    QString wslEnv = qEnvironmentVariable("WSL_DISTRO_NAME");
    if (!wslEnv.isEmpty()) {
        // In WSL, check Windows processes
        process.start("cmd.exe", QStringList() << "/c" << "tasklist | findstr Discord");
        process.waitForFinished(3000);
        QString output = process.readAllStandardOutput();
        bool discordFound = output.contains("Discord", Qt::CaseInsensitive);
        qDebug() << "WSL Discord check:" << (discordFound ? "Found" : "Not found");
        return discordFound;
    } else {
        // Native Linux
        process.start("pgrep", QStringList() << "-f" << "discord");
        process.waitForFinished(3000);
        bool discordFound = process.exitCode() == 0;
        qDebug() << "Linux Discord check:" << (discordFound ? "Found" : "Not found");
        return discordFound;
    }
}

void DiscordRPC::connectToDiscord()
{
    if (m_connected || m_reconnectAttempts >= MAX_RECONNECT_ATTEMPTS) {
        return;
    }
    
    QString socketPath = findDiscordSocket();
    if (socketPath.isEmpty()) {
        qDebug() << "Discord not found, retrying in 5 seconds...";
        if (m_reconnectAttempts < MAX_RECONNECT_ATTEMPTS) {
            m_reconnectAttempts++;
            m_reconnectTimer->start();
        }
        return;
    }
    
    // Handle WSL case
    if (socketPath == "WSL_WINDOWS_DISCORD") {
        qDebug() << "WSL detected - using Windows Discord bridge";
        // For WSL, we'll simulate a connection and use a different method
        // This could involve creating a PowerShell script or using WSL interop
        simulateWSLConnection();
        return;
    }
    
    if (m_socket) {
        m_socket->deleteLater();
    }
    
    m_socket = new QLocalSocket(this);
    connect(m_socket, &QLocalSocket::connected, this, &DiscordRPC::onSocketConnected);
    connect(m_socket, &QLocalSocket::disconnected, this, &DiscordRPC::onSocketDisconnected);
    connect(m_socket, QOverload<QLocalSocket::LocalSocketError>::of(&QLocalSocket::errorOccurred), this, &DiscordRPC::onSocketError);
    connect(m_socket, &QLocalSocket::readyRead, this, &DiscordRPC::onSocketReadyRead);
    
    qDebug() << "Connecting to Discord socket:" << socketPath;
    m_socket->connectToServer(socketPath);
}

QString DiscordRPC::findDiscordSocket()
{
    // First try Unix sockets for native Linux Discord
    QStringList socketPaths;
    QString runtimeDir = qEnvironmentVariable("XDG_RUNTIME_DIR");
    
    if (!runtimeDir.isEmpty()) {
        for (int i = 0; i < 10; ++i) {
            socketPaths << QString("%1/discord-ipc-%2").arg(runtimeDir).arg(i);
        }
    }
    
    // Fallback to tmp directory
    for (int i = 0; i < 10; ++i) {
        socketPaths << QString("/tmp/discord-ipc-%1").arg(i);
    }
    
    // Check which socket exists and is accessible
    for (const QString &path : socketPaths) {
        QFileInfo info(path);
    // Only need the socket to exist; permissions may vary (discord creates srwxr-xr-x)
    if (info.exists()) {
            return path;
        }
    }
    
    // If we're in WSL, try to detect and use Windows Discord
    QString wslEnv = qEnvironmentVariable("WSL_DISTRO_NAME");
    if (!wslEnv.isEmpty()) {
        QString mode = qEnvironmentVariable("THESHODE_WSL_MODE", "simulate").toLower();
        // mode: simulate (default), native (force attempt), off (treat as native), bridge (same as simulate but different label)
        if (mode == "native" || mode == "off") {
            qDebug() << "WSL environment detected but forcing native Discord socket search (THESHODE_WSL_MODE=" << mode << ")";
            return QString(); // return empty so caller will go to reconnect attempts
        }
        if (mode == "bridge") {
            qDebug() << "WSL bridge mode enabled - writing status file for external bridge";
        } else {
            qDebug() << "Detected WSL environment, defaulting to simulation mode (set THESHODE_WSL_MODE=native to force)";
        }
        return "WSL_WINDOWS_DISCORD"; // triggers simulation / bridge
    }
    
    return QString(); // Discord not found
}

void DiscordRPC::onSocketConnected()
{
    qDebug() << "Connected to Discord!";
    m_connected = true;
    m_reconnectAttempts = 0;
    m_readyReceived = false;
    
    sendHandshake();
    
    // Pre-create idle activity data but delay actual send until READY
    setIdleActivity(); // This sets internal fields & marks m_activitySet; actual send gated by READY
    
    // Start the update timer
    m_updateTimer->start();
}

void DiscordRPC::onSocketDisconnected()
{
    qDebug() << "Disconnected from Discord";
    m_connected = false;
    m_handshakeSent = false;
    m_readyReceived = false;
    m_updateTimer->stop();
    
    // Try to reconnect
    if (m_initialized && m_reconnectAttempts < MAX_RECONNECT_ATTEMPTS) {
        m_reconnectTimer->start();
    }
}

void DiscordRPC::onSocketError()
{
    if (m_socket) {
        qDebug() << "Discord socket error:" << m_socket->errorString();
    }
    m_connected = false;
    m_readyReceived = false;
    
    // Try to reconnect
    if (m_initialized && m_reconnectAttempts < MAX_RECONNECT_ATTEMPTS) {
        m_reconnectAttempts++;
        m_reconnectTimer->start();
    }
}

void DiscordRPC::onSocketReadyRead()
{
    if (!m_socket) return;
    m_readBuffer.append(m_socket->readAll());

    // Parse frames: [opcode:4][length:4][json]
    while (true) {
        if (m_readBuffer.size() < 8) {
            break; // need more
        }
        quint32 opcode = qFromLittleEndian<quint32>(reinterpret_cast<const uchar*>(m_readBuffer.constData()));
        quint32 length = qFromLittleEndian<quint32>(reinterpret_cast<const uchar*>(m_readBuffer.constData()+4));
        if (m_readBuffer.size() < 8 + static_cast<int>(length)) {
            break; // wait for rest of payload
        }
        QByteArray payload = m_readBuffer.mid(8, length);
        m_readBuffer.remove(0, 8 + length);

        QJsonParseError jerr; 
        QJsonDocument doc = QJsonDocument::fromJson(payload, &jerr);
        if (jerr.error != QJsonParseError::NoError) {
            qDebug() << "Discord RPC: JSON parse error" << jerr.errorString();
            continue;
        }
        QJsonObject obj = doc.object();
        QString evt = obj.value("evt").toString();
        QString cmd = obj.value("cmd").toString();
        qDebug() << "Discord RPC frame op=" << opcode << "evt=" << evt << "cmd=" << cmd;

        if (opcode == 3) { // PING
            // Reply with PONG (opcode 4) echoing same payload
            sendCommand(4, obj);
        }
        if (evt == "READY" && !m_readyReceived) {
            m_readyReceived = true;
            qDebug() << "Discord RPC READY received";
            // Now safe to send any queued activity
            if (m_activitySet) {
                updateActivity(m_currentDetails, m_currentState, m_currentLargeImage, m_currentLargeImageText, m_currentSmallImage, m_currentSmallImageText);
            }
        }
        // Handle error events
        if (evt == "ERROR") {
            QJsonObject data = obj.value("data").toObject();
            qDebug() << "Discord RPC ERROR" << data.value("message").toString() << "code" << data.value("code").toInt();
        }
    }
}

void DiscordRPC::sendHandshake()
{
    if (!m_socket || !m_connected || m_handshakeSent) {
        return;
    }
    
    QJsonObject handshake;
    handshake["v"] = 1;
    handshake["client_id"] = DISCORD_APP_ID;
    
    sendCommand(0, handshake); // Opcode 0 = handshake
    m_handshakeSent = true;
    
    qDebug() << "Sent handshake to Discord";
}

void DiscordRPC::sendCommand(int opcode, const QJsonObject &data)
{
    if (!m_socket || !m_connected) {
        return;
    }
    
    QJsonDocument doc(data);
    QByteArray payload = doc.toJson(QJsonDocument::Compact);
    
    // Discord IPC packet format: [opcode: 4 bytes][length: 4 bytes][data: length bytes]
    QByteArray packet;
    packet.resize(8 + payload.size());
    
    // Write opcode (little endian)
    qToLittleEndian(static_cast<quint32>(opcode), reinterpret_cast<uchar*>(packet.data()));
    
    // Write length (little endian)
    qToLittleEndian(static_cast<quint32>(payload.size()), reinterpret_cast<uchar*>(packet.data() + 4));
    
    // Write payload
    memcpy(packet.data() + 8, payload.data(), payload.size());
    
    m_socket->write(packet);
    m_socket->flush();
}

void DiscordRPC::shutdown()
{
    if (!m_initialized) {
        return;
    }
    
    m_updateTimer->stop();
    m_reconnectTimer->stop();
    clearActivity();
    
    if (m_socket) {
        m_socket->disconnectFromServer();
        m_socket->deleteLater();
        m_socket = nullptr;
    }
    
    m_initialized = false;
    m_connected = false;
    m_handshakeSent = false;
    m_reconnectAttempts = 0;
    
    qDebug() << "Discord RPC shutdown";
}

void DiscordRPC::updateActivity(const QString &details, const QString &state,
                               const QString &largeImageKey, const QString &largeImageText,
                               const QString &smallImageKey, const QString &smallImageText)
{
    if (!m_initialized) {
        return;
    }
    
    m_currentDetails = details;
    m_currentState = state;
    m_currentLargeImage = largeImageKey.isEmpty() ? "theshode_logo" : largeImageKey;
    m_currentLargeImageText = largeImageText.isEmpty() ? "TheShode Code Editor" : largeImageText;
    m_currentSmallImage = smallImageKey;
    m_currentSmallImageText = smallImageText;
    
    // Create Discord activity payload
    QJsonObject activity;
    if (!m_currentDetails.isEmpty()) {
        activity["details"] = m_currentDetails;
    }
    if (!m_currentState.isEmpty()) {
        activity["state"] = m_currentState;
    }
    
    QJsonObject timestamps;
    timestamps["start"] = m_startTime.toSecsSinceEpoch();
    activity["timestamps"] = timestamps;
    
    QJsonObject assets;
    assets["large_image"] = m_currentLargeImage;
    assets["large_text"] = m_currentLargeImageText;
    if (!m_currentSmallImage.isEmpty()) {
        assets["small_image"] = m_currentSmallImage;
        assets["small_text"] = m_currentSmallImageText;
    }
    activity["assets"] = assets;
    
    sendActivity(activity);
    m_activitySet = true;
    
    qDebug() << "Discord activity updated:" << m_currentDetails << "|" << m_currentState;
}

void DiscordRPC::sendActivity(const QJsonObject &activity)
{
    if (m_wslMode) {
        // Use WSL-specific method
        updateActivityViaWSL(activity);
        return;
    }
    // Must be connected, handshake done, and have received READY
    if (!m_connected || !m_handshakeSent || !m_readyReceived) {
        return;
    }
    
    QJsonObject command;
    command["cmd"] = "SET_ACTIVITY";
    command["nonce"] = QString::number(QDateTime::currentMSecsSinceEpoch());
    
    QJsonObject args;
    args["pid"] = QCoreApplication::applicationPid();
    args["activity"] = activity;
    command["args"] = args;
    
    sendCommand(1, command); // Opcode 1 = frame
}

void DiscordRPC::clearActivity()
{
    if (!m_initialized || !m_activitySet) {
        return;
    }
    // Only send clear if fully ready
    if (m_connected && m_handshakeSent && m_readyReceived) {
        QJsonObject command;
        command["cmd"] = "SET_ACTIVITY";
        command["nonce"] = QString::number(QDateTime::currentMSecsSinceEpoch());
        
        QJsonObject args;
        args["pid"] = QCoreApplication::applicationPid();
        // Empty activity clears the presence
        command["args"] = args;
        
        sendCommand(1, command); // Opcode 1 = frame
    }
    
    m_currentDetails.clear();
    m_currentState.clear();
    m_currentLargeImage.clear();
    m_currentLargeImageText.clear();
    m_currentSmallImage.clear();
    m_currentSmallImageText.clear();
    
    m_activitySet = false;
    
    qDebug() << "Discord activity cleared";
}

void DiscordRPC::setIdleActivity()
{
    updateActivity("In the editor", "Idle", "theshode_logo", "TheShode Code Editor");
}

void DiscordRPC::setEditingActivity(const QString &fileName, const QString &language)
{
    QString formattedFileName = formatFileName(fileName);
    QString detectedLanguage = language.isEmpty() ? getLanguageFromExtension(fileName) : language;
    
    QString details = QString("Editing %1").arg(formattedFileName);
    QString state = detectedLanguage.isEmpty() ? "Plain text" : QString("%1 file").arg(detectedLanguage);
    
    QString smallImage = detectedLanguage.toLower().replace(" ", "_");
    QString smallImageText = QString("%1 file").arg(detectedLanguage);
    
    updateActivity(details, state, "theshode_logo", "TheShode Code Editor", smallImage, smallImageText);
}

void DiscordRPC::setFileExplorerActivity()
{
    updateActivity("Browsing files", "In file explorer", "theshode_logo", "TheShode Code Editor", "folder", "File Explorer");
}

void DiscordRPC::setTerminalActivity()
{
    updateActivity("Using terminal", "In integrated terminal", "theshode_logo", "TheShode Code Editor", "terminal", "Terminal");
}

void DiscordRPC::onFileOpened(const QString &filePath)
{
    if (filePath.isEmpty()) {
        setIdleActivity();
    } else {
        setEditingActivity(filePath);
    }
}

void DiscordRPC::onFileClosed()
{
    setIdleActivity();
}

void DiscordRPC::onApplicationStateChanged()
{
    // This could be called when switching between different parts of the application
    // For now, we'll just update the timestamp
    updatePresence();
}

void DiscordRPC::updatePresence()
{
    if (!m_initialized || !m_activitySet || !m_connected || !m_readyReceived) {
        return;
    }
    
    // Re-send the current activity to keep it alive
    updateActivity(m_currentDetails, m_currentState, m_currentLargeImage, 
                  m_currentLargeImageText, m_currentSmallImage, m_currentSmallImageText);
}

QString DiscordRPC::getLanguageFromExtension(const QString &fileName)
{
    QFileInfo fileInfo(fileName);
    QString extension = fileInfo.suffix().toLower();
    
    // Map common file extensions to language names
    static const QHash<QString, QString> extensionMap = {
        {"cpp", "C++"},
        {"cxx", "C++"},
        {"cc", "C++"},
        {"c", "C"},
        {"h", "C/C++"},
        {"hpp", "C++"},
        {"hxx", "C++"},
        {"py", "Python"},
        {"js", "JavaScript"},
        {"ts", "TypeScript"},
        {"java", "Java"},
        {"cs", "C#"},
        {"php", "PHP"},
        {"rb", "Ruby"},
        {"rs", "Rust"},
        {"go", "Go"},
        {"swift", "Swift"},
        {"kt", "Kotlin"},
        {"scala", "Scala"},
        {"html", "HTML"},
        {"htm", "HTML"},
        {"css", "CSS"},
        {"scss", "SCSS"},
        {"sass", "Sass"},
        {"less", "Less"},
        {"xml", "XML"},
        {"json", "JSON"},
        {"yaml", "YAML"},
        {"yml", "YAML"},
        {"toml", "TOML"},
        {"ini", "INI"},
        {"cfg", "Config"},
        {"conf", "Config"},
        {"sh", "Shell"},
        {"bash", "Bash"},
        {"zsh", "Zsh"},
        {"fish", "Fish"},
        {"ps1", "PowerShell"},
        {"bat", "Batch"},
        {"cmd", "Batch"},
        {"sql", "SQL"},
        {"md", "Markdown"},
        {"rst", "reStructuredText"},
        {"tex", "LaTeX"},
        {"r", "R"},
        {"m", "MATLAB"},
        {"pl", "Perl"},
        {"lua", "Lua"},
        {"vim", "Vim Script"},
        {"dockerfile", "Docker"},
        {"cmake", "CMake"},
        {"make", "Makefile"},
        {"pro", "Qt Project"},
        {"pri", "Qt Include"},
        {"qrc", "Qt Resource"},
        {"ui", "Qt UI"}
    };
    
    return extensionMap.value(extension, QString());
}

QString DiscordRPC::formatFileName(const QString &filePath)
{
    QFileInfo fileInfo(filePath);
    QString fileName = fileInfo.fileName();
    
    // Limit filename length for Discord
    if (fileName.length() > 30) {
        fileName = fileName.left(27) + "...";
    }
    
    return fileName;
}

void DiscordRPC::simulateWSLConnection()
{
    qDebug() << "Simulating Discord connection for WSL environment";
    
    m_wslMode = true;
    m_connected = true;
    m_handshakeSent = true;
    m_reconnectAttempts = 0;
    
    // Set initial idle activity
    setIdleActivity();
    
    // Start the update timer
    m_updateTimer->start();
    
    qDebug() << "WSL Discord simulation active - Rich Presence will be logged";
    qDebug() << "To attempt native Linux Discord inside WSL, install Discord (flatpak / tar) and set env THESHODE_WSL_MODE=native before launching TheShode.";
    qDebug() << "To use a Windows bridge, set THESHODE_WSL_MODE=bridge and run a bridge script on Windows that reads /tmp/theshode_discord_status.json via \\wsl$ share and forwards it.";
}

void DiscordRPC::updateActivityViaWSL(const QJsonObject &activity)
{
    // For WSL, we'll create a simple status file that could be read by a bridge
    // or just log the activity for now
    
    QString details = activity["details"].toString();
    QString state = activity["state"].toString();
    
    qDebug() << "=== Discord Rich Presence (WSL Mode) ===";
    qDebug() << "Application: TheShode Code Editor";
    qDebug() << "Details:" << details;
    qDebug() << "State:" << state;
    qDebug() << "========================================";
    
    qDebug() << "";
    qDebug() << "SETUP INSTRUCTIONS FOR DISCORD RICH PRESENCE:";
    qDebug() << "1. Go to https://discord.com/developers/applications";
    qDebug() << "2. Create a new application named 'TheShode'";
    qDebug() << "3. Copy the Application ID from General Information";
    qDebug() << "4. Replace DISCORD_APP_ID in DiscordRPC.cpp with your ID";
    qDebug() << "5. Upload 'theshode_logo' image in Rich Presence > Art Assets";
    qDebug() << "6. Make sure Discord desktop app is running (not web version)";
    qDebug() << "";
    
    // Optionally, create a status file in temp directory
    QString tempDir = QStandardPaths::writableLocation(QStandardPaths::TempLocation);
    QString statusFile = tempDir + "/theshode_discord_status.json";
    
    QJsonObject statusData;
    statusData["application"] = "TheShode";
    statusData["application_id"] = DISCORD_APP_ID;
    statusData["details"] = details;
    statusData["state"] = state;
    statusData["timestamp"] = QDateTime::currentDateTime().toString(Qt::ISODate);
    statusData["pid"] = QCoreApplication::applicationPid();
    statusData["instructions"] = "See console output for setup instructions";
    
    QFile file(statusFile);
    if (file.open(QIODevice::WriteOnly)) {
        QJsonDocument doc(statusData);
        file.write(doc.toJson());
        file.close();
        qDebug() << "Discord status file created at:" << statusFile;
        qDebug() << "You can use this file to create a bridge to Windows Discord if needed.";
    }
}
