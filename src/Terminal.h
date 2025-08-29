#ifndef TERMINAL_H
#define TERMINAL_H

#include <QWidget>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QTextEdit>
#include <QLineEdit>
#include <QProcess>
#include <QLabel>
#include <QComboBox>
#include <QPushButton>
#include <QScrollBar>
#include <QTabWidget>
#include <QTimer>
#include <QSocketNotifier>
#include <QFont>
#include <unistd.h>
#include <pty.h>
#include <termios.h>

class TerminalWidget;

class Terminal : public QWidget
{
    Q_OBJECT

public:
    explicit Terminal(QWidget *parent = nullptr);
    ~Terminal();

public slots:
    void newTerminalTab();
    void closeCurrentTab();
    void clear();
    void changeDirectory(const QString &path);
    void setWorkspaceDirectory(const QString &path);

private slots:
    void onTabCloseRequested(int index);
    void onCurrentTabChanged(int index);

private:
    void setupUI();
    void createNewTerminal(const QString &title = "Terminal");

    QVBoxLayout *m_layout;
    QHBoxLayout *m_toolbarLayout;
    QTabWidget *m_tabWidget;
    QPushButton *m_newTabButton;
    QPushButton *m_clearButton;
    QComboBox *m_shellCombo;
    
    QString m_currentDirectory;
    QString m_defaultShell;
    int m_terminalCounter;
};

class TerminalWidget : public QTextEdit
{
    Q_OBJECT

public:
    explicit TerminalWidget(const QString &shell = "/bin/bash", QWidget *parent = nullptr);
    ~TerminalWidget();

    void changeDirectory(const QString &path);
    void sendCommand(const QString &command);
    void paste();
    void setStartupDirectory(const QString &path);

protected:
    void keyPressEvent(QKeyEvent *event) override;
    void mousePressEvent(QMouseEvent *event) override;
    void wheelEvent(QWheelEvent *event) override;
    void resizeEvent(QResizeEvent *event) override;

private slots:
    void readFromTerminal();
    void handleTerminalError();

private:
    void setupTerminal();
    void setupUI();
    void writeToTerminal(const QString &data);
    void writeToTerminal(const char *data, int length);
    void updateTerminalSize();
    void insertText(const QString &text);
    void handleEscapeSequence(const QString &sequence);
    void moveCursor(int row, int col);
    void clearScreen();
    void scrollToBottom();
    QString processAnsiSequences(const QString &data);

    int m_masterFd;
    int m_slaveFd;
    pid_t m_shellPid;
    QSocketNotifier *m_notifier;
    QTimer *m_resizeTimer;
    
    QString m_shell;
    QString m_currentBuffer;
    QString m_startupDirectory;
    QStringList m_lines;
    int m_currentRow;
    int m_currentCol;
    int m_maxRows;
    int m_maxCols;
    
    QFont m_terminalFont;
    QColor m_backgroundColor;
    QColor m_textColor;
    QColor m_cursorColor;
    
    struct termios m_originalTermios;
};

#endif // TERMINAL_H
