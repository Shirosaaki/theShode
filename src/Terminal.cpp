#include "Terminal.h"
#include <QDir>
#include <QFont>
#include <QScrollBar>
#include <QKeyEvent>
#include <QApplication>
#include <QClipboard>
#include <QStandardPaths>
#include <QDebug>
#include <QTextCursor>
#include <QTextBlock>
#include <QMouseEvent>
#include <QWheelEvent>
#include <QResizeEvent>
#include <QTimer>
#include <QSocketNotifier>
#include <sys/ioctl.h>
#include <sys/wait.h>
#include <signal.h>
#include <fcntl.h>
#include <cstdlib>
#include <unistd.h>
#include <errno.h>
#include <cstring>

Terminal::Terminal(QWidget *parent)
    : QWidget(parent)
    , m_layout(nullptr)
    , m_toolbarLayout(nullptr)
    , m_tabWidget(nullptr)
    , m_newTabButton(nullptr)
    , m_clearButton(nullptr)
    , m_shellCombo(nullptr)
    , m_currentDirectory("/home/matheocampanella/DELIV/TheShode")  // Set to workspace directory
    , m_defaultShell(qgetenv("SHELL").isEmpty() ? "/bin/bash" : QString(qgetenv("SHELL")))
    , m_terminalCounter(1)
{
    // Fallback to home if workspace doesn't exist
    if (!QDir(m_currentDirectory).exists()) {
        m_currentDirectory = QDir::homePath();
    }
    
    setupUI();
    createNewTerminal("Terminal 1");
}

Terminal::~Terminal()
{
    // Cleanup is handled by individual TerminalWidget destructors
}

void Terminal::setupUI()
{
    // Set dark theme styling
    setStyleSheet(
        "QWidget {"
        "    background-color: #1e1e1e;"
        "    color: #ffffff;"
        "}"
        "QTabWidget {"
        "    background-color: #1e1e1e;"
        "    border: none;"
        "}"
        "QTabWidget::pane {"
        "    border: 1px solid #333333;"
        "    background-color: #0c0c0c;"
        "}"
        "QTabWidget::tab-bar {"
        "    alignment: left;"
        "}"
        "QTabBar::tab {"
        "    background-color: #2d2d30;"
        "    color: #ffffff;"
        "    border: 1px solid #333333;"
        "    padding: 8px 16px;"
        "    margin-right: 2px;"
        "    border-bottom: none;"
        "}"
        "QTabBar::tab:selected {"
        "    background-color: #0c0c0c;"
        "    border-bottom: 2px solid #007ACC;"
        "}"
        "QTabBar::tab:hover {"
        "    background-color: #3c3c3c;"
        "}"
        "QTabBar::close-button {"
        "    image: none;"
        "    background-color: transparent;"
        "    border-radius: 2px;"
        "    margin: 2px;"
        "}"
        "QTabBar::close-button:hover {"
        "    background-color: #e81123;"
        "}"
        "QComboBox {"
        "    background-color: #3c3c3c;"
        "    color: #ffffff;"
        "    border: 1px solid #555555;"
        "    border-radius: 4px;"
        "    padding: 3px 5px;"
        "    min-width: 100px;"
        "}"
        "QPushButton {"
        "    background-color: #0e639c;"
        "    color: #ffffff;"
        "    border: none;"
        "    border-radius: 4px;"
        "    padding: 5px 10px;"
        "    font-weight: bold;"
        "}"
        "QPushButton:hover {"
        "    background-color: #1177bb;"
        "}"
        "QPushButton:pressed {"
        "    background-color: #0d5a8a;"
        "}"
    );

    m_layout = new QVBoxLayout(this);
    m_layout->setContentsMargins(0, 0, 0, 0);
    m_layout->setSpacing(0);

    // Create toolbar
    QWidget *toolbar = new QWidget();
    toolbar->setFixedHeight(40);
    m_toolbarLayout = new QHBoxLayout(toolbar);
    m_toolbarLayout->setContentsMargins(8, 5, 8, 5);

    // Shell selector
    QLabel *shellLabel = new QLabel("Shell:");
    shellLabel->setStyleSheet("color: #ffffff; font-weight: bold;");
    m_shellCombo = new QComboBox();
    m_shellCombo->addItems({"/bin/bash", "/bin/zsh", "/bin/sh", "/bin/fish"});
    m_shellCombo->setCurrentText(m_defaultShell);

    // Buttons
    m_newTabButton = new QPushButton("New Terminal");
    m_clearButton = new QPushButton("Clear");

    m_toolbarLayout->addWidget(shellLabel);
    m_toolbarLayout->addWidget(m_shellCombo);
    m_toolbarLayout->addStretch();
    m_toolbarLayout->addWidget(m_newTabButton);
    m_toolbarLayout->addWidget(m_clearButton);

    // Create tab widget for multiple terminals
    m_tabWidget = new QTabWidget();
    m_tabWidget->setTabsClosable(true);
    m_tabWidget->setMovable(true);

    // Add widgets to main layout
    m_layout->addWidget(toolbar);
    m_layout->addWidget(m_tabWidget, 1);

    // Connect signals
    connect(m_newTabButton, &QPushButton::clicked, this, &Terminal::newTerminalTab);
    connect(m_clearButton, &QPushButton::clicked, this, &Terminal::clear);
    connect(m_tabWidget, &QTabWidget::tabCloseRequested, this, &Terminal::onTabCloseRequested);
    connect(m_tabWidget, &QTabWidget::currentChanged, this, &Terminal::onCurrentTabChanged);
}

void Terminal::createNewTerminal(const QString &title)
{
    QString shell = m_shellCombo->currentText();
    TerminalWidget *terminal = new TerminalWidget(shell, this);
    
    // Use current directory as startup directory
    terminal->setStartupDirectory(m_currentDirectory);
    
    int index = m_tabWidget->addTab(terminal, title);
    m_tabWidget->setCurrentIndex(index);
}

void Terminal::newTerminalTab()
{
    m_terminalCounter++;
    createNewTerminal(QString("Terminal %1").arg(m_terminalCounter));
}

void Terminal::closeCurrentTab()
{
    int currentIndex = m_tabWidget->currentIndex();
    if (currentIndex >= 0) {
        onTabCloseRequested(currentIndex);
    }
}

void Terminal::clear()
{
    TerminalWidget *current = qobject_cast<TerminalWidget*>(m_tabWidget->currentWidget());
    if (current) {
        current->clear();
    }
}

void Terminal::changeDirectory(const QString &path)
{
    m_currentDirectory = path;
    // Apply to current terminal
    TerminalWidget *current = qobject_cast<TerminalWidget*>(m_tabWidget->currentWidget());
    if (current) {
        current->changeDirectory(path);
    }
}

void Terminal::setWorkspaceDirectory(const QString &path)
{
    if (QDir(path).exists()) {
        m_currentDirectory = path;
        // Send cd command to all existing terminals
        for (int i = 0; i < m_tabWidget->count(); ++i) {
            TerminalWidget *terminal = qobject_cast<TerminalWidget*>(m_tabWidget->widget(i));
            if (terminal) {
                terminal->sendCommand(QString("cd \"%1\"").arg(path));
            }
        }
    }
}

void Terminal::onTabCloseRequested(int index)
{
    if (m_tabWidget->count() <= 1) {
        return; // Keep at least one terminal
    }
    
    QWidget *widget = m_tabWidget->widget(index);
    m_tabWidget->removeTab(index);
    delete widget;
}

void Terminal::onCurrentTabChanged(int index)
{
    Q_UNUSED(index)
    // Could implement tab-specific actions here
}

// TerminalWidget implementation
TerminalWidget::TerminalWidget(const QString &shell, QWidget *parent)
    : QTextEdit(parent)
    , m_masterFd(-1)
    , m_slaveFd(-1)
    , m_shellPid(-1)
    , m_notifier(nullptr)
    , m_resizeTimer(nullptr)
    , m_shell(shell)
    , m_startupDirectory(QDir::homePath())
    , m_currentRow(0)
    , m_currentCol(0)
    , m_maxRows(24)
    , m_maxCols(80)
    , m_terminalFont("Consolas", 12)
    , m_backgroundColor(QColor(12, 12, 12))
    , m_textColor(QColor(204, 204, 204))
    , m_cursorColor(QColor(255, 255, 255))
{
    setupUI();
    // setupTerminal() will be called after setStartupDirectory()
}

TerminalWidget::~TerminalWidget()
{
    if (m_shellPid > 0) {
        kill(m_shellPid, SIGTERM);
        int status;
        waitpid(m_shellPid, &status, WNOHANG);
    }
    
    if (m_notifier) {
        delete m_notifier;
    }
    
    if (m_masterFd >= 0) {
        ::close(m_masterFd);
    }
}

void TerminalWidget::setupUI()
{
    setFont(m_terminalFont);
    
    // Set terminal-like styling
    setStyleSheet(QString(
        "QTextEdit {"
        "    background-color: %1;"
        "    color: %2;"
        "    border: none;"
        "    font-family: 'Consolas', 'Monaco', 'Courier New', monospace;"
        "    font-size: 12px;"
        "    selection-background-color: #264f78;"
        "    selection-color: #ffffff;"
        "}"
    ).arg(m_backgroundColor.name()).arg(m_textColor.name()));
    
    setVerticalScrollBarPolicy(Qt::ScrollBarAsNeeded);
    setHorizontalScrollBarPolicy(Qt::ScrollBarAsNeeded);
    setWordWrapMode(QTextOption::NoWrap);
    setUndoRedoEnabled(false);
    
    // Setup resize timer
    m_resizeTimer = new QTimer(this);
    m_resizeTimer->setSingleShot(true);
    m_resizeTimer->setInterval(100);
    connect(m_resizeTimer, &QTimer::timeout, this, &TerminalWidget::updateTerminalSize);
}

void TerminalWidget::setupTerminal()
{
    // Create pseudo-terminal
    if (openpty(&m_masterFd, &m_slaveFd, nullptr, nullptr, nullptr) == -1) {
        insertText("Failed to create pseudo-terminal\n");
        return;
    }

    // Fork and start shell
    m_shellPid = fork();
    
    if (m_shellPid == 0) {
        // Child process
        ::close(m_masterFd);
        
        // Create new session
        setsid();
        
        // Set controlling terminal
        ioctl(m_slaveFd, TIOCSCTTY, 0);
        
        // Duplicate file descriptors
        dup2(m_slaveFd, STDIN_FILENO);
        dup2(m_slaveFd, STDOUT_FILENO);
        dup2(m_slaveFd, STDERR_FILENO);
        
        if (m_slaveFd > 2) {
            ::close(m_slaveFd);
        }
        
        // Set environment variables for a cleaner terminal
        setenv("TERM", "xterm-256color", 1);
        setenv("COLUMNS", "80", 1);
        setenv("LINES", "24", 1);
        
        // For a cleaner terminal experience, disable some startup files
        if (m_shell.contains("zsh")) {
            setenv("ZDOTDIR", "/tmp", 1);  // Use empty zsh config
        }
        
        // Change to startup directory
        const char* startupDir = m_startupDirectory.toLocal8Bit().constData();
        if (chdir(startupDir) == -1) {
            chdir(getenv("HOME"));
        }
        
        // Execute shell
        if (m_shell.contains("bash")) {
            execl(m_shell.toLocal8Bit().constData(), 
                  m_shell.toLocal8Bit().constData(), 
                  "--norc", "--noprofile", 
                  nullptr);
        } else if (m_shell.contains("zsh")) {
            execl(m_shell.toLocal8Bit().constData(), 
                  m_shell.toLocal8Bit().constData(), 
                  "--no-rcs", 
                  nullptr);
        } else {
            execl(m_shell.toLocal8Bit().constData(), 
                  m_shell.toLocal8Bit().constData(), 
                  nullptr);
        }
        _exit(1);
    } else if (m_shellPid > 0) {
        // Parent process
        ::close(m_slaveFd);
        m_slaveFd = -1;
        
        // Set master fd to non-blocking
        int flags = fcntl(m_masterFd, F_GETFL);
        fcntl(m_masterFd, F_SETFL, flags | O_NONBLOCK);
        
        // Setup socket notifier for reading
        m_notifier = new QSocketNotifier(m_masterFd, QSocketNotifier::Read, this);
        connect(m_notifier, &QSocketNotifier::activated, this, &TerminalWidget::readFromTerminal);
        
        // Wait a bit for shell to start, then update terminal size
        QTimer::singleShot(100, this, &TerminalWidget::updateTerminalSize);
        
    } else {
        insertText("Failed to fork shell process\n");
        if (m_masterFd >= 0) {
            ::close(m_masterFd);
            m_masterFd = -1;
        }
        if (m_slaveFd >= 0) {
            ::close(m_slaveFd);
            m_slaveFd = -1;
        }
    }
}

void TerminalWidget::keyPressEvent(QKeyEvent *event)
{
    if (m_masterFd < 0) {
        return;
    }

    // Handle copy/paste shortcuts before sending to terminal
    if (event->modifiers() == (Qt::ControlModifier | Qt::ShiftModifier)) {
        if (event->key() == Qt::Key_C) {
            // Copy selected text
            copy();
            return;
        } else if (event->key() == Qt::Key_V) {
            // Paste from clipboard
            paste();
            return;
        }
    }

    QString text = event->text();
    
    // Handle special keys
    QByteArray data;
    
    switch (event->key()) {
        case Qt::Key_Return:
        case Qt::Key_Enter:
            data = "\r";
            break;
        case Qt::Key_Backspace:
            data = "\x7f";
            break;
        case Qt::Key_Tab:
            data = "\t";
            break;
        case Qt::Key_Escape:
            data = "\x1b";
            break;
        case Qt::Key_Up:
            data = "\x1b[A";
            break;
        case Qt::Key_Down:
            data = "\x1b[B";
            break;
        case Qt::Key_Right:
            data = "\x1b[C";
            break;
        case Qt::Key_Left:
            data = "\x1b[D";
            break;
        case Qt::Key_Home:
            data = "\x1b[H";
            break;
        case Qt::Key_End:
            data = "\x1b[F";
            break;
        case Qt::Key_PageUp:
            data = "\x1b[5~";
            break;
        case Qt::Key_PageDown:
            data = "\x1b[6~";
            break;
        case Qt::Key_Delete:
            data = "\x1b[3~";
            break;
        default:
            // Handle Ctrl combinations (but not Ctrl+Shift)
            if (event->modifiers() == Qt::ControlModifier) {
                if (event->key() >= Qt::Key_A && event->key() <= Qt::Key_Z) {
                    char ctrl = event->key() - Qt::Key_A + 1;
                    data = QByteArray(1, ctrl);
                }
            } else if (!text.isEmpty()) {
                data = text.toUtf8();
            }
            break;
    }
    
    if (!data.isEmpty()) {
        writeToTerminal(data.constData(), data.length());
    }
}

void TerminalWidget::mousePressEvent(QMouseEvent *event)
{
    // Allow text selection
    QTextEdit::mousePressEvent(event);
}

void TerminalWidget::wheelEvent(QWheelEvent *event)
{
    // Allow scrolling
    QTextEdit::wheelEvent(event);
}

void TerminalWidget::resizeEvent(QResizeEvent *event)
{
    QTextEdit::resizeEvent(event);
    if (m_resizeTimer) {
        m_resizeTimer->start();
    }
}

void TerminalWidget::readFromTerminal()
{
    if (m_masterFd < 0) {
        return;
    }
    
    char buffer[4096];  // Larger buffer for better performance
    ssize_t bytesRead = read(m_masterFd, buffer, sizeof(buffer) - 1);
    
    if (bytesRead > 0) {
        buffer[bytesRead] = '\0';
        
        // Convert to QString with proper UTF-8 handling
        QString newData = QString::fromUtf8(buffer, bytesRead);
        
        // Add to current buffer to handle partial sequences
        m_currentBuffer += newData;
        
        // Process the accumulated data
        QString processedData = processAnsiSequences(m_currentBuffer);
        
        if (!processedData.isEmpty()) {
            insertText(processedData);
            scrollToBottom();
        }
        
        // Clear the buffer after processing
        // In a more sophisticated implementation, we might keep incomplete sequences
        m_currentBuffer.clear();
        
    } else if (bytesRead == 0) {
        // End of file - process terminated
        insertText("\n[Process completed]\n");
        if (m_notifier) {
            m_notifier->setEnabled(false);
        }
    } else {
        // Error occurred
        int error = errno;
        if (error == EAGAIN || error == EWOULDBLOCK) {
            // No data available right now, this is normal for non-blocking reads
            return;
        } else {
            // Real error occurred
            insertText(QString("\n[Terminal read error: %1]\n").arg(strerror(error)));
            if (m_notifier) {
                m_notifier->setEnabled(false);
            }
        }
    }
}

QString TerminalWidget::processAnsiSequences(const QString &data)
{
    if (data.isEmpty()) {
        return QString();
    }
    
    QString result;
    result.reserve(data.length()); // Reserve space to avoid reallocations
    
    for (int i = 0; i < data.length(); ++i) {
        QChar ch = data.at(i);
        
        // Handle escape sequences
        if (ch == '\x1b' && i + 1 < data.length()) {
            QChar next = data.at(i + 1);
            
            if (next == '[') {
                // CSI (Control Sequence Introducer) sequences
                int j = i + 2;
                QString sequence;
                
                // Collect the sequence parameters and command
                while (j < data.length()) {
                    QChar c = data.at(j);
                    sequence += c;
                    // CSI sequences end with a letter or specific characters
                    if ((c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z') || c == '~' || c == '@' || c == '`') {
                        break;
                    }
                    j++;
                }
                
                if (j < data.length()) {
                    // Check for specific sequences we want to handle
                    if (sequence == "2J" || sequence == "H" || sequence == "1;1H") {
                        // Clear screen sequences
                        result += "\x1b[" + sequence; // Keep clear screen sequences
                    } else if (sequence.endsWith("J") || sequence.endsWith("K")) {
                        // Other clear sequences (clear line, etc.)
                        result += "\x1b[" + sequence;
                    }
                    // Skip other CSI sequences
                    i = j;
                    continue;
                }
            } else if (next == ']') {
                // OSC (Operating System Command) sequences
                int j = i + 2;
                while (j < data.length()) {
                    if (data.at(j) == '\x07') {
                        // BEL terminator
                        i = j;
                        break;
                    } else if (data.at(j) == '\x1b' && j + 1 < data.length() && data.at(j + 1) == '\\') {
                        // ESC \ terminator
                        i = j + 1;
                        break;
                    }
                    j++;
                }
                continue;
            } else if (next == '(' || next == ')' || next == '*' || next == '+') {
                // Character set selection sequences - skip 3 characters
                if (i + 2 < data.length()) {
                    i += 2;
                    continue;
                }
            } else if (next == '#') {
                // DEC sequences like ESC # 8
                if (i + 2 < data.length()) {
                    i += 2;
                    continue;
                }
            } else if (next == '=' || next == '>' || next == '<') {
                // Application/numeric keypad modes
                i++;
                continue;
            } else if (next == 'D' || next == 'E' || next == 'H' || next == 'M' || next == 'Z' || 
                      next == '7' || next == '8' || next == 'c') {
                // Single character escape sequences
                i++;
                continue;
            } else {
                // Unknown escape sequence - skip 2 characters
                i++;
                continue;
            }
        }
        
        // Handle special characters
        if (ch == '\r') {
            // Keep carriage return for proper handling in insertText
            result += ch;
        } else if (ch == '\n') {
            // Keep newline
            result += ch;
        } else if (ch == '\x07') {
            // Bell - ignore
            continue;
        } else if (ch == '\x0e' || ch == '\x0f') {
            // Shift In/Shift Out - ignore
            continue;
        } else if (ch.unicode() >= 32 || ch == '\t' || ch == '\x08' || ch == '\x7f') {
            // Printable characters, tab, and backspace characters
            result += ch;
        }
        // Ignore other control characters
    }
    
    return result;
}

void TerminalWidget::handleTerminalError()
{
    insertText("\n[Terminal error occurred]\n");
}

void TerminalWidget::writeToTerminal(const QString &data)
{
    writeToTerminal(data.toUtf8().constData(), data.toUtf8().length());
}

void TerminalWidget::writeToTerminal(const char *data, int length)
{
    if (m_masterFd >= 0) {
        write(m_masterFd, data, length);
    }
}

void TerminalWidget::updateTerminalSize()
{
    if (m_masterFd < 0) {
        return;
    }
    
    QFontMetrics metrics(m_terminalFont);
    int charWidth = metrics.horizontalAdvance('M');
    int charHeight = metrics.height();
    
    QRect rect = this->rect();
    m_maxCols = rect.width() / charWidth;
    m_maxRows = rect.height() / charHeight;
    
    if (m_maxCols < 1) m_maxCols = 80;
    if (m_maxRows < 1) m_maxRows = 24;
    
    struct winsize ws;
    ws.ws_row = m_maxRows;
    ws.ws_col = m_maxCols;
    ws.ws_xpixel = rect.width();
    ws.ws_ypixel = rect.height();
    
    ioctl(m_masterFd, TIOCSWINSZ, &ws);
}

void TerminalWidget::insertText(const QString &text)
{
    QTextCursor cursor = textCursor();
    cursor.movePosition(QTextCursor::End);
    
    // Process the text character by character and handle escape sequences
    for (int i = 0; i < text.length(); ++i) {
        QChar ch = text.at(i);
        
        // Handle escape sequences for clear commands
        if (ch == '\x1b' && i + 1 < text.length() && text.at(i + 1) == '[') {
            // Look for clear screen sequences
            QString sequence;
            int j = i + 2;
            while (j < text.length() && text.at(j) != 'J' && text.at(j) != 'H' && text.at(j) != 'K') {
                sequence += text.at(j);
                j++;
            }
            
            if (j < text.length()) {
                QChar terminator = text.at(j);
                if (terminator == 'J') {
                    if (sequence == "2" || sequence.isEmpty()) {
                        // Clear entire screen
                        clear();
                        i = j;
                        continue;
                    } else if (sequence == "1") {
                        // Clear from cursor to beginning of screen
                        // For simplicity, just clear everything
                        clear();
                        i = j;
                        continue;
                    }
                } else if (terminator == 'H' && (sequence == "1;1" || sequence.isEmpty())) {
                    // Move cursor to home position - for clear, just move to top
                    cursor.movePosition(QTextCursor::Start);
                    setTextCursor(cursor);
                    i = j;
                    continue;
                } else if (terminator == 'K') {
                    // Clear line sequences - ignore for now
                    i = j;
                    continue;
                }
            }
        }
        
        if (ch == '\x08') {
            // Backspace - move cursor back and delete character
            if (cursor.position() > 0) {
                cursor.movePosition(QTextCursor::PreviousCharacter, QTextCursor::KeepAnchor);
                cursor.removeSelectedText();
            }
        } else if (ch == '\x7f') {
            // DEL character - also treat as backspace
            if (cursor.position() > 0) {
                cursor.movePosition(QTextCursor::PreviousCharacter, QTextCursor::KeepAnchor);
                cursor.removeSelectedText();
            }
        } else if (ch == '\r') {
            // Carriage return - check if followed by \n
            if (i + 1 < text.length() && text.at(i + 1) == '\n') {
                // \r\n sequence - treat as newline
                cursor.insertText("\n");
                i++; // Skip the following \n
            } else {
                // Standalone \r - move to beginning of current line
                cursor.movePosition(QTextCursor::StartOfLine);
            }
        } else if (ch == '\n') {
            // Newline
            cursor.insertText("\n");
        } else if (ch == '\t') {
            // Tab - insert 4 spaces for consistent display
            cursor.insertText("    ");
        } else if (ch.isPrint()) {
            // Regular printable characters
            cursor.insertText(QString(ch));
        }
        // Ignore other control characters that we don't handle
    }
    
    setTextCursor(cursor);
}

void TerminalWidget::handleEscapeSequence(const QString &sequence)
{
    // Basic ANSI escape sequence handling
    // This is a simplified implementation
    Q_UNUSED(sequence)
}

void TerminalWidget::moveCursor(int row, int col)
{
    Q_UNUSED(row)
    Q_UNUSED(col)
    // Cursor movement implementation
}

void TerminalWidget::clearScreen()
{
    clear();
}

void TerminalWidget::scrollToBottom()
{
    QScrollBar *scrollBar = verticalScrollBar();
    scrollBar->setValue(scrollBar->maximum());
}

void TerminalWidget::changeDirectory(const QString &path)
{
    // For PTY terminals, we don't send cd commands directly
    // The shell will handle directory changes internally
    // This method is mainly used during initialization
    Q_UNUSED(path)
}

void TerminalWidget::sendCommand(const QString &command)
{
    if (m_masterFd >= 0) {
        QString cmd = command + "\n";
        writeToTerminal(cmd);
    }
}

void TerminalWidget::paste()
{
    QClipboard *clipboard = QApplication::clipboard();
    QString text = clipboard->text();
    if (!text.isEmpty() && m_masterFd >= 0) {
        writeToTerminal(text);
    }
}

void TerminalWidget::setStartupDirectory(const QString &path)
{
    m_startupDirectory = path;
    // Now that we have the startup directory, initialize the terminal
    if (m_masterFd == -1) {  // Only setup if not already done
        setupTerminal();
    }
}
