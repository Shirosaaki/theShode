#ifndef DISCORDRPC_H
#define DISCORDRPC_H

#include <QObject>
#include <QTimer>
#include <QString>
#include <QDateTime>
#include <QLocalSocket>
#include <QJsonObject>
#include <QByteArray>
#include <QHash>

class DiscordRPC : public QObject
{
    Q_OBJECT

public:
    explicit DiscordRPC(QObject *parent = nullptr);
    ~DiscordRPC();

    void initialize();
    void shutdown();
    void updateActivity(const QString &details, const QString &state = QString(), 
                       const QString &largeImageKey = QString(), const QString &largeImageText = QString(),
                       const QString &smallImageKey = QString(), const QString &smallImageText = QString());
    void clearActivity();
    
    // Predefined activities
    void setIdleActivity();
    void setEditingActivity(const QString &fileName, const QString &language = QString());
    void setFileExplorerActivity();
    void setTerminalActivity();

public slots:
    void onFileOpened(const QString &filePath);
    void onFileClosed();
    void onApplicationStateChanged();

private slots:
    void updatePresence();
    void onSocketConnected();
    void onSocketDisconnected();
    void onSocketError();
    void onSocketReadyRead();

private:
    void setupTimer();
    void connectToDiscord();
    void simulateWSLConnection();
    void sendHandshake();
    void sendActivity(const QJsonObject &activity);
    void sendCommand(int opcode, const QJsonObject &data);
    void updateActivityViaWSL(const QJsonObject &activity);
    bool isDiscordRunning();
    QString getLanguageFromExtension(const QString &fileName);
    QString formatFileName(const QString &filePath);
    QString findDiscordSocket();
    
    QTimer *m_updateTimer;
    QTimer *m_reconnectTimer;
    QLocalSocket *m_socket;
    QDateTime m_startTime;
    
    QString m_currentDetails;
    QString m_currentState;
    QString m_currentLargeImage;
    QString m_currentLargeImageText;
    QString m_currentSmallImage;
    QString m_currentSmallImageText;
    
    bool m_initialized;
    bool m_connected;
    bool m_activitySet;
    bool m_handshakeSent;
    bool m_wslMode;
    bool m_readyReceived; // Discord READY frame received
    
    int m_reconnectAttempts;
    static const int MAX_RECONNECT_ATTEMPTS = 5;
    
    // Discord application ID - you'll need to create one at https://discord.com/developers/applications
    static const QString DISCORD_APP_ID;
    QByteArray m_readBuffer; // buffer for assembling frames from socket
};

#endif // DISCORDRPC_H
