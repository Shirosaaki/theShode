#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>
#include <QSplitter>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QMenuBar>
#include <QToolBar>
#include <QStatusBar>
#include <QAction>
#include <QFileDialog>
#include <QTabWidget>
#include <QApplication>
#include <QSettings>
#include <QDir>
#include <QWidget>
#include <QLabel>
#include <QPushButton>
#include <QMouseEvent>
#include <QScrollArea>
#include <QPixmap>
#include <QMovie>

class FileExplorer;
class CodeEditor;
class Terminal;
class ThemeManager;
class DiscordRPC;
class FindDialog;

class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    MainWindow(QWidget *parent = nullptr);
    ~MainWindow();
    
    // Set initial directory from command line
    void setInitialDirectory(const QString &path);

private slots:
    void openFile();
    void openFolder();
    void newFile();
    void saveFile();
    void saveAsFile();
    void exit();
    void toggleFileExplorer();
    void toggleTerminal();
    void changeTheme();
    void openFileInEditor(const QString &filePath);
    void createNewFileInExplorer(const QString &filePath);
    void createNewFolderInExplorer(const QString &folderPath);
    void selectBackground();
    void clearBackground();
    void performFileSearch(const QString &searchTerm);
    void showFindDialog();
    void showFindAndReplaceDialog();

private:
    void createMenuBar();
    void createStatusBar();
    void createCustomTitleBar();
    
protected:
    void mousePressEvent(QMouseEvent *event) override;
    void mouseMoveEvent(QMouseEvent *event) override;
    void mouseReleaseEvent(QMouseEvent *event) override;
    void setupLayout();
    void connectSignals();
    void loadSettings();
    void saveSettings();
    void restoreBackgroundForFile(const QString &filePath, CodeEditor *editor);
    void saveOpenFiles();
    void restoreOpenFiles();
    void applyLastBackgroundToNewFile(CodeEditor *editor);
    bool isImageFile(const QString &filePath);
    void openImageInViewer(const QString &filePath);

    // UI Components
    QWidget *m_centralWidget;
    QSplitter *m_mainSplitter;
    QSplitter *m_rightSplitter;
    
    // Custom title bar
    QWidget *m_titleBar;
    QLabel *m_titleLabel;
    QLabel *m_iconLabel;
    QPushButton *m_minimizeButton;
    QPushButton *m_maximizeButton;
    QPushButton *m_closeButton;
    
    FileExplorer *m_fileExplorer;
    QTabWidget *m_editorTabs;
    Terminal *m_terminal;
    
    // Menu and toolbar
    QMenuBar *m_menuBar;
    QToolBar *m_toolBar;
    QStatusBar *m_statusBar;
    
    // Actions
    QAction *m_openFileAction;
    QAction *m_openFolderAction;
    QAction *m_newFileAction;
    QAction *m_saveFileAction;
    QAction *m_saveAsFileAction;
    QAction *m_exitAction;
    QAction *m_toggleFileExplorerAction;
    QAction *m_toggleTerminalAction;
    QAction *m_changeThemeAction;
    QAction *m_selectBackgroundAction;
    QAction *m_clearBackgroundAction;
    QAction *m_findAction;
    QAction *m_findReplaceAction;
    
    QString m_currentFolder;
    QString m_lastBackgroundPath;
    
    // Find dialog
    FindDialog *m_findDialog;
    
    // Discord Rich Presence
    DiscordRPC *m_discordRPC;
    
    // Window dragging
    QPoint m_dragPosition;
    bool m_dragging;
};

#endif // MAINWINDOW_H
