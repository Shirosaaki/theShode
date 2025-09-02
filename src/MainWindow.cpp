#include "MainWindow.h"
#include "FileExplorer.h"
#include "CodeEditor.h"
#include "Terminal.h"
#include "ThemeManager.h"
#include "ThemeCustomizationDialog.h"
#include "DiscordRPC.h"
#include "FindDialog.h"
#include <QMessageBox>
#include <QFileInfo>
#include <QTextStream>
#include <QDialog>
#include <QTextEdit>
#include <QLabel>
#include <QSettings>
#include <QScrollArea>
#include <QPixmap>
#include <QMovie>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QPushButton>

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
    , m_centralWidget(nullptr)
    , m_mainSplitter(nullptr)
    , m_rightSplitter(nullptr)
    , m_fileExplorer(nullptr)
    , m_editorTabs(nullptr)
    , m_terminal(nullptr)
    , m_titleBar(nullptr)
    , m_titleLabel(nullptr)
    , m_iconLabel(nullptr)
    , m_minimizeButton(nullptr)
    , m_maximizeButton(nullptr)
    , m_closeButton(nullptr)
    , m_discordRPC(nullptr)
    , m_findDialog(nullptr)
    , m_dragging(false)
{
    setWindowTitle("TheShode - Modern Code Editor");
    setMinimumSize(1200, 800);
    resize(1600, 1000);
    
    // Set window icon from embedded resource
    setWindowIcon(QIcon(":/icons/lauma.webp"));
    
    // Enable dark window frame where possible
    setAttribute(Qt::WA_TranslucentBackground, false);
    setWindowFlags(Qt::Window | Qt::FramelessWindowHint);
    
    // Set main window styling with dark theme
    setStyleSheet(
        "QMainWindow {"
        "    background-color: #1e1e1e;"
        "    border: 2px solid #333333;"
        "}"
    );
    
    // Create custom title bar and window frame
    createCustomTitleBar();
    
    // Create UI components
    createMenuBar();
    createStatusBar();
    setupLayout();
    connectSignals();
    
    // Load settings after UI is set up
    loadSettings();
    
    // Restore previously open files
    restoreOpenFiles();
}

MainWindow::~MainWindow()
{
    saveOpenFiles();
    saveSettings();
}

void MainWindow::createCustomTitleBar()
{
    // Create title bar widget
    m_titleBar = new QWidget(this);
    m_titleBar->setFixedHeight(35);
    m_titleBar->setStyleSheet(
        "QWidget {"
        "    background-color: #2d2d30;"
        "    border-bottom: 1px solid #333333;"
        "}"
        "QPushButton {"
        "    background-color: transparent;"
        "    border: none;"
        "    color: #ffffff;"
        "    font-size: 14px;"
        "    font-weight: bold;"
        "    min-width: 30px;"
        "    max-width: 30px;"
        "    min-height: 30px;"
        "    max-height: 30px;"
        "}"
        "QPushButton:hover {"
        "    background-color: #3c3c3c;"
        "}"
        "QPushButton#closeButton:hover {"
        "    background-color: #e81123;"
        "}"
        "QLabel {"
        "    color: #ffffff;"
        "    font-weight: bold;"
        "    padding: 5px;"
        "}"
    );
    
    QHBoxLayout *titleLayout = new QHBoxLayout(m_titleBar);
    titleLayout->setContentsMargins(10, 0, 0, 0);
    titleLayout->setSpacing(5);
    
    // Add icon
    m_iconLabel = new QLabel();
    QPixmap iconPixmap(":/icons/lauma.webp");
    if (!iconPixmap.isNull()) {
        m_iconLabel->setPixmap(iconPixmap.scaled(24, 24, Qt::KeepAspectRatio, Qt::SmoothTransformation));
    }
    titleLayout->addWidget(m_iconLabel);
    
    // Add title
    m_titleLabel = new QLabel("TheShode - Modern Code Editor");
    titleLayout->addWidget(m_titleLabel);
    
    // Add spacer
    titleLayout->addStretch();
    
    // Add window controls
    m_minimizeButton = new QPushButton("−");
    m_maximizeButton = new QPushButton("☐");
    m_closeButton = new QPushButton("✕");
    m_closeButton->setObjectName("closeButton");
    
    titleLayout->addWidget(m_minimizeButton);
    titleLayout->addWidget(m_maximizeButton);
    titleLayout->addWidget(m_closeButton);
    
    // Connect button signals
    connect(m_minimizeButton, &QPushButton::clicked, this, &QWidget::showMinimized);
    connect(m_maximizeButton, &QPushButton::clicked, [this]() {
        if (isMaximized()) {
            showNormal();
        } else {
            showMaximized();
        }
    });
    connect(m_closeButton, &QPushButton::clicked, this, &QWidget::close);
}

void MainWindow::createMenuBar()
{
    // Create custom menu bar widget instead of using the built-in one
    m_menuBar = new QMenuBar(this);
    m_menuBar->setMaximumHeight(32); // Set maximum height but allow content to determine actual height
    m_menuBar->setStyleSheet(
        "QMenuBar {"
        "    background-color: #2d2d30;"
        "    color: #ffffff;"
        "    border: none;"
        "    border-bottom: 1px solid #333333;"
        "    padding: 4px 8px;"
        "    font-size: 13px;"
        "}"
        "QMenuBar::item {"
        "    background-color: transparent;"
        "    padding: 6px 12px;"
        "    border-radius: 4px;"
        "    margin: 0px 2px;"
        "    font-size: 13px;"
        "}"
        "QMenuBar::item:selected {"
        "    background-color: #007ACC;"
        "    border: 1px solid #000000;"
        "}"
        "QMenu {"
        "    background-color: #2d2d30;"
        "    color: #ffffff;"
        "    border: 1px solid #333333;"
        "}"
        "QMenu::item {"
        "    padding: 8px 25px;"
        "}"
        "QMenu::item:selected {"
        "    background-color: #007ACC;"
        "}"
    );
    
    // File Menu
    QMenu *fileMenu = m_menuBar->addMenu("&File");
    
    m_newFileAction = new QAction("&New File", this);
    m_newFileAction->setShortcut(QKeySequence::New);
    m_newFileAction->setStatusTip("Create a new file");
    fileMenu->addAction(m_newFileAction);
    
    m_openFileAction = new QAction("&Open File", this);
    m_openFileAction->setShortcut(QKeySequence::Open);
    m_openFileAction->setStatusTip("Open an existing file");
    fileMenu->addAction(m_openFileAction);
    
    m_openFolderAction = new QAction("Open &Folder", this);
    m_openFolderAction->setShortcut(QKeySequence("Ctrl+Shift+O"));
    m_openFolderAction->setStatusTip("Open a folder");
    fileMenu->addAction(m_openFolderAction);
    
    fileMenu->addSeparator();
    
    m_saveFileAction = new QAction("&Save", this);
    m_saveFileAction->setShortcut(QKeySequence::Save);
    m_saveFileAction->setStatusTip("Save the current file");
    fileMenu->addAction(m_saveFileAction);
    
    m_saveAsFileAction = new QAction("Save &As...", this);
    m_saveAsFileAction->setShortcut(QKeySequence::SaveAs);
    m_saveAsFileAction->setStatusTip("Save the file with a new name");
    fileMenu->addAction(m_saveAsFileAction);
    
    fileMenu->addSeparator();
    
    m_exitAction = new QAction("E&xit", this);
    m_exitAction->setShortcut(QKeySequence::Quit);
    m_exitAction->setStatusTip("Exit the application");
    fileMenu->addAction(m_exitAction);
    
    // Edit Menu
    QMenu *editMenu = m_menuBar->addMenu("&Edit");
    
    m_findAction = new QAction("&Find", this);
    m_findAction->setShortcut(QKeySequence::Find);
    m_findAction->setStatusTip("Find text in the current file");
    editMenu->addAction(m_findAction);
    
    m_findReplaceAction = new QAction("Find and &Replace", this);
    m_findReplaceAction->setShortcut(QKeySequence::Replace);
    m_findReplaceAction->setStatusTip("Find and replace text in the current file");
    editMenu->addAction(m_findReplaceAction);
    
    // View Menu
    QMenu *viewMenu = m_menuBar->addMenu("&View");
    
    m_toggleFileExplorerAction = new QAction("Toggle &File Explorer", this);
    m_toggleFileExplorerAction->setShortcut(QKeySequence("Ctrl+Shift+E"));
    m_toggleFileExplorerAction->setCheckable(true);
    m_toggleFileExplorerAction->setChecked(true);
    viewMenu->addAction(m_toggleFileExplorerAction);
    
    m_toggleTerminalAction = new QAction("Toggle &Terminal", this);
    m_toggleTerminalAction->setShortcut(QKeySequence("Ctrl+`"));
    m_toggleTerminalAction->setCheckable(true);
    m_toggleTerminalAction->setChecked(true);
    viewMenu->addAction(m_toggleTerminalAction);
    
    viewMenu->addSeparator();
    
    m_changeThemeAction = new QAction("&Change Theme", this);
    m_changeThemeAction->setStatusTip("Change the editor theme");
    viewMenu->addAction(m_changeThemeAction);
    
    // Background Menu
    QMenu *backgroundMenu = m_menuBar->addMenu("&Background");
    
    m_selectBackgroundAction = new QAction("&Select Background Media", this);
    m_selectBackgroundAction->setShortcut(QKeySequence("Ctrl+B"));
    m_selectBackgroundAction->setStatusTip("Select background image or video for the code editor");
    backgroundMenu->addAction(m_selectBackgroundAction);
    
    m_clearBackgroundAction = new QAction("&Clear Background", this);
    m_clearBackgroundAction->setShortcut(QKeySequence("Ctrl+Shift+B"));
    m_clearBackgroundAction->setStatusTip("Clear the background media");
    backgroundMenu->addAction(m_clearBackgroundAction);
}

void MainWindow::createStatusBar()
{
    m_statusBar = statusBar();
    m_statusBar->showMessage("Ready");
}

void MainWindow::setupLayout()
{
    m_centralWidget = new QWidget;
    setCentralWidget(m_centralWidget);
    
    // Create main vertical layout to include title bar
    QVBoxLayout *mainLayout = new QVBoxLayout(m_centralWidget);
    mainLayout->setContentsMargins(0, 0, 0, 0);
    mainLayout->setSpacing(0);
    
    // Add title bar first (at the top)
    mainLayout->addWidget(m_titleBar);
    
    // Add menu bar after title bar
    mainLayout->addWidget(m_menuBar);
    
    // Create main horizontal splitter
    m_mainSplitter = new QSplitter(Qt::Horizontal);
    m_mainSplitter->setStyleSheet(
        "QSplitter {"
        "    background-color: #1e1e1e;"
        "}"
        "QSplitter::handle {"
        "    background-color: #000000;"
        "    border: 1px solid #333333;"
        "    border-radius: 3px;"
        "    margin: 2px;"
        "}"
        "QSplitter::handle:horizontal {"
        "    width: 6px;"
        "}"
        "QSplitter::handle:vertical {"
        "    height: 6px;"
        "}"
        "QSplitter::handle:pressed {"
        "    background-color: #007ACC;"
        "}"
    );
    
    // Create file explorer
    m_fileExplorer = new FileExplorer();
    m_fileExplorer->setMinimumWidth(200);
    m_fileExplorer->setMaximumWidth(400);
    
    // Create right vertical splitter for editor and terminal
    m_rightSplitter = new QSplitter(Qt::Vertical);
    m_rightSplitter->setStyleSheet(
        "QSplitter {"
        "    background-color: #1e1e1e;"
        "}"
        "QSplitter::handle {"
        "    background-color: #000000;"
        "    border: 1px solid #333333;"
        "    border-radius: 3px;"
        "    margin: 2px;"
        "}"
        "QSplitter::handle:horizontal {"
        "    width: 6px;"
        "}"
        "QSplitter::handle:vertical {"
        "    height: 6px;"
        "}"
        "QSplitter::handle:pressed {"
        "    background-color: #007ACC;"
        "}"
    );
    
    // Create editor tabs
    m_editorTabs = new QTabWidget();
    m_editorTabs->setTabsClosable(true);
    m_editorTabs->setMovable(true);
    m_editorTabs->setStyleSheet(
        "QTabWidget {"
        "    background-color: #1e1e1e;"
        "    border: 2px solid #000000;"
        "    border-radius: 8px;"
        "}"
        "QTabWidget::pane {"
        "    border: 2px solid #000000;"
        "    border-radius: 8px;"
        "    background-color: #1e1e1e;"
        "    margin-top: -1px;"
        "}"
        "QTabWidget::tab-bar {"
        "    alignment: left;"
        "}"
        "QTabBar::tab {"
        "    background-color: #2d2d30;"
        "    color: #ffffff;"
        "    border: 2px solid #000000;"
        "    border-bottom: none;"
        "    padding: 8px 16px;"
        "    margin-right: 2px;"
        "    border-top-left-radius: 6px;"
        "    border-top-right-radius: 6px;"
        "}"
        "QTabBar::tab:selected {"
        "    background-color: #1e1e1e;"
        "    border-bottom: 2px solid #007ACC;"
        "}"
        "QTabBar::tab:hover {"
        "    background-color: #3c3c3c;"
        "    border-color: #007ACC;"
        "}"
        "QTabBar::close-button {"
        "    image: none;"
        "    background-color: transparent;"
        "    border-radius: 2px;"
        "    margin: 2px;"
        "}"
        "QTabBar::close-button:hover {"
        "    background-color: #e81123;"
        "    border: 1px solid #000000;"
        "}"
    );
    
    // Create terminal
    m_terminal = new Terminal();
    m_terminal->setMinimumHeight(150);
    m_terminal->setMaximumHeight(400);
    
    // Add widgets to right splitter
    m_rightSplitter->addWidget(m_editorTabs);
    m_rightSplitter->addWidget(m_terminal);
    m_rightSplitter->setSizes({600, 200});
    
    // Add widgets to main splitter
    m_mainSplitter->addWidget(m_fileExplorer);
    m_mainSplitter->addWidget(m_rightSplitter);
    m_mainSplitter->setSizes({250, 1000});
    
    // Add main splitter to the layout
    mainLayout->addWidget(m_mainSplitter);
    
    // Set central widget styling
    m_centralWidget->setStyleSheet(
        "QWidget {"
        "    background-color: #1e1e1e;"
        "}"
    );
}

void MainWindow::connectSignals()
{
    // Menu actions
    connect(m_newFileAction, &QAction::triggered, this, &MainWindow::newFile);
    connect(m_openFileAction, &QAction::triggered, this, &MainWindow::openFile);
    connect(m_openFolderAction, &QAction::triggered, this, &MainWindow::openFolder);
    connect(m_saveFileAction, &QAction::triggered, this, &MainWindow::saveFile);
    connect(m_saveAsFileAction, &QAction::triggered, this, &MainWindow::saveAsFile);
    connect(m_exitAction, &QAction::triggered, this, &MainWindow::exit);
    connect(m_toggleFileExplorerAction, &QAction::triggered, this, &MainWindow::toggleFileExplorer);
    connect(m_toggleTerminalAction, &QAction::triggered, this, &MainWindow::toggleTerminal);
    connect(m_changeThemeAction, &QAction::triggered, this, &MainWindow::changeTheme);
    connect(m_selectBackgroundAction, &QAction::triggered, this, &MainWindow::selectBackground);
    connect(m_clearBackgroundAction, &QAction::triggered, this, &MainWindow::clearBackground);
    connect(m_findAction, &QAction::triggered, this, &MainWindow::showFindDialog);
    connect(m_findReplaceAction, &QAction::triggered, this, &MainWindow::showFindAndReplaceDialog);
    
    // File explorer signals
    connect(m_fileExplorer, &FileExplorer::fileDoubleClicked, this, &MainWindow::openFileInEditor);
    connect(m_fileExplorer, &FileExplorer::createNewFile, this, &MainWindow::createNewFileInExplorer);
    connect(m_fileExplorer, &FileExplorer::createNewFolder, this, &MainWindow::createNewFolderInExplorer);
    connect(m_fileExplorer, &FileExplorer::searchRequested, this, &MainWindow::performFileSearch);
    
    // Editor tabs
    connect(m_editorTabs, &QTabWidget::tabCloseRequested, [this](int index) {
        QWidget *widget = m_editorTabs->widget(index);
        m_editorTabs->removeTab(index);
        delete widget;
        
        // Update Discord activity when closing a tab
        if (m_discordRPC) {
            if (m_editorTabs->count() == 0) {
                m_discordRPC->setIdleActivity();
            } else {
                // Get the current active tab
                CodeEditor *editor = qobject_cast<CodeEditor*>(m_editorTabs->currentWidget());
                if (editor && !editor->filePath().isEmpty()) {
                    m_discordRPC->onFileOpened(editor->filePath());
                }
            }
        }
    });
    
    // Update Discord when switching tabs
    connect(m_editorTabs, &QTabWidget::currentChanged, [this](int index) {
        if (m_discordRPC) {
            if (index >= 0) {
                CodeEditor *editor = qobject_cast<CodeEditor*>(m_editorTabs->widget(index));
                if (editor && !editor->filePath().isEmpty()) {
                    m_discordRPC->onFileOpened(editor->filePath());
                } else {
                    m_discordRPC->setIdleActivity();
                }
            } else {
                m_discordRPC->setIdleActivity();
            }
        }
    });
    
    // Initialize Discord Rich Presence
    m_discordRPC = new DiscordRPC(this);
    m_discordRPC->initialize();
}

void MainWindow::openFile()
{
    QString fileName = QFileDialog::getOpenFileName(this, "Open File", m_currentFolder);
    if (!fileName.isEmpty()) {
        openFileInEditor(fileName);
    }
}

void MainWindow::openFolder()
{
    QString folderName = QFileDialog::getExistingDirectory(this, "Open Folder", m_currentFolder);
    if (!folderName.isEmpty()) {
        m_currentFolder = folderName;
        m_fileExplorer->setRootPath(folderName);
        m_statusBar->showMessage(QString("Opened folder: %1").arg(folderName));
        
        // Update terminal directory to the new workspace folder
        if (m_terminal) {
            m_terminal->setWorkspaceDirectory(folderName);
        }
        
        // Save the folder immediately
        QSettings settings;
        settings.setValue("lastFolder", m_currentFolder);
    }
}

void MainWindow::newFile()
{
    CodeEditor *editor = new CodeEditor();
    int index = m_editorTabs->addTab(editor, "Untitled");
    m_editorTabs->setCurrentIndex(index);
    
    // Apply the last used background to the new file
    applyLastBackgroundToNewFile(editor);
}

void MainWindow::saveFile()
{
    CodeEditor *currentEditor = qobject_cast<CodeEditor*>(m_editorTabs->currentWidget());
    if (currentEditor) {
        currentEditor->saveFile();
    }
}

void MainWindow::saveAsFile()
{
    CodeEditor *currentEditor = qobject_cast<CodeEditor*>(m_editorTabs->currentWidget());
    if (currentEditor) {
        currentEditor->saveAsFile();
    }
}

void MainWindow::exit()
{
    QApplication::quit();
}

void MainWindow::toggleFileExplorer()
{
    bool visible = m_fileExplorer->isVisible();
    m_fileExplorer->setVisible(!visible);
}

void MainWindow::toggleTerminal()
{
    bool visible = m_terminal->isVisible();
    m_terminal->setVisible(!visible);
}

void MainWindow::changeTheme()
{
    ThemeCustomizationDialog dialog(this);
    if (dialog.exec() == QDialog::Accepted) {
        // Theme has been applied by the dialog
        // Optionally, we could emit a signal or do additional updates here
        statusBar()->showMessage("Custom theme applied", 2000);
    } else {
        // User cancelled, restore original theme if needed
        // The dialog should handle this internally
        statusBar()->showMessage("Theme change cancelled", 2000);
    }
}

void MainWindow::openFileInEditor(const QString &filePath)
{
    // Check if it's an image file first
    if (isImageFile(filePath)) {
        openImageInViewer(filePath);
        return;
    }
    
    // Check if file is already open
    for (int i = 0; i < m_editorTabs->count(); ++i) {
        CodeEditor *editor = qobject_cast<CodeEditor*>(m_editorTabs->widget(i));
        if (editor && editor->filePath() == filePath) {
            m_editorTabs->setCurrentIndex(i);
            return;
        }
    }
    
    // Open new file
    CodeEditor *editor = new CodeEditor();
    if (editor->openFile(filePath)) {
        QFileInfo fileInfo(filePath);
        int index = m_editorTabs->addTab(editor, fileInfo.fileName());
        m_editorTabs->setCurrentIndex(index);
        m_statusBar->showMessage(QString("Opened: %1").arg(filePath));
        
        // Update terminal directory to the file's directory
        if (m_terminal) {
            QString fileDir = fileInfo.absolutePath();
            m_terminal->setWorkspaceDirectory(fileDir);
        }
        
        // Restore background for this file
        restoreBackgroundForFile(filePath, editor);
        
        // If no specific background was found, apply the last used background
        if (editor->backgroundMediaPath().isEmpty()) {
            applyLastBackgroundToNewFile(editor);
        }
        
        // Update Discord Rich Presence
        if (m_discordRPC) {
            m_discordRPC->onFileOpened(filePath);
        }
    } else {
        delete editor;
        QMessageBox::warning(this, "Error", QString("Could not open file: %1").arg(filePath));
    }
}

void MainWindow::createNewFileInExplorer(const QString &filePath)
{
    QFile file(filePath);
    if (file.open(QIODevice::WriteOnly)) {
        file.close();
        m_statusBar->showMessage(QString("Created file: %1").arg(filePath));
        
        // Open the newly created file and apply last background
        openFileInEditor(filePath);
    } else {
        QMessageBox::warning(this, "Error", QString("Could not create file: %1").arg(filePath));
    }
}

void MainWindow::createNewFolderInExplorer(const QString &folderPath)
{
    QDir dir;
    if (dir.mkpath(folderPath)) {
        m_statusBar->showMessage(QString("Created folder: %1").arg(folderPath));
    } else {
        QMessageBox::warning(this, "Error", QString("Could not create folder: %1").arg(folderPath));
    }
}

void MainWindow::selectBackground()
{
    CodeEditor *currentEditor = qobject_cast<CodeEditor*>(m_editorTabs->currentWidget());
    if (currentEditor) {
        // Get the current file path
        QString filePath = currentEditor->filePath();
        if (filePath.isEmpty()) {
            QMessageBox::information(this, "No File", "Please save the file first to set a background.");
            return;
        }
        
        // Let the editor select the background
        currentEditor->selectBackgroundMedia();
        
        // Save the background path in settings if one was selected
        QString backgroundPath = currentEditor->backgroundMediaPath();
        if (!backgroundPath.isEmpty()) {
            QSettings settings;
            settings.setValue(QString("backgrounds/%1").arg(filePath), backgroundPath);
            
            // Update the last background path
            m_lastBackgroundPath = backgroundPath;
            settings.setValue("lastBackground", m_lastBackgroundPath);
        }
    } else {
        QMessageBox::information(this, "No Editor", "Please open a file first to set a background.");
    }
}

void MainWindow::clearBackground()
{
    CodeEditor *currentEditor = qobject_cast<CodeEditor*>(m_editorTabs->currentWidget());
    if (currentEditor) {
        QString filePath = currentEditor->filePath();
        currentEditor->clearBackground();
        m_statusBar->showMessage("Background cleared");
        
        // Remove background from settings
        if (!filePath.isEmpty()) {
            QSettings settings;
            settings.remove(QString("backgrounds/%1").arg(filePath));
        }
    }
}

void MainWindow::loadSettings()
{
    QSettings settings;
    
    // Restore last opened folder
    m_currentFolder = settings.value("lastFolder", QDir::homePath()).toString();
    if (!m_currentFolder.isEmpty() && QDir(m_currentFolder).exists()) {
        m_fileExplorer->setRootPath(m_currentFolder);
        
        // Set terminal workspace directory to the restored folder
        if (m_terminal) {
            m_terminal->setWorkspaceDirectory(m_currentFolder);
        }
    }
    
    // Restore last background path
    m_lastBackgroundPath = settings.value("lastBackground").toString();
    
    // Restore window geometry
    restoreGeometry(settings.value("geometry").toByteArray());
    restoreState(settings.value("windowState").toByteArray());
}

void MainWindow::saveSettings()
{
    QSettings settings;
    
    // Save current folder
    settings.setValue("lastFolder", m_currentFolder);
    
    // Save window geometry
    settings.setValue("geometry", saveGeometry());
    settings.setValue("windowState", saveState());
}

void MainWindow::restoreBackgroundForFile(const QString &filePath, CodeEditor *editor)
{
    if (!editor || filePath.isEmpty()) {
        return;
    }
    
    QSettings settings;
    QString backgroundPath = settings.value(QString("backgrounds/%1").arg(filePath)).toString();
    
    if (!backgroundPath.isEmpty() && QFileInfo::exists(backgroundPath)) {
        editor->setBackgroundMedia(backgroundPath);
    }
}

void MainWindow::saveOpenFiles()
{
    QSettings settings;
    QStringList openFiles;
    int currentIndex = m_editorTabs->currentIndex();
    
    // Save list of open files
    for (int i = 0; i < m_editorTabs->count(); ++i) {
        CodeEditor *editor = qobject_cast<CodeEditor*>(m_editorTabs->widget(i));
        if (editor && !editor->filePath().isEmpty()) {
            openFiles.append(editor->filePath());
        }
    }
    
    settings.setValue("openFiles", openFiles);
    settings.setValue("currentFileIndex", currentIndex);
}

void MainWindow::restoreOpenFiles()
{
    QSettings settings;
    QStringList openFiles = settings.value("openFiles").toStringList();
    int currentIndex = settings.value("currentFileIndex", 0).toInt();
    
    // Open previously opened files
    for (const QString &filePath : openFiles) {
        if (QFileInfo::exists(filePath)) {
            openFileInEditor(filePath);
        }
    }
    
    // Restore the current tab
    if (currentIndex >= 0 && currentIndex < m_editorTabs->count()) {
        m_editorTabs->setCurrentIndex(currentIndex);
    }
}

void MainWindow::applyLastBackgroundToNewFile(CodeEditor *editor)
{
    if (!editor || m_lastBackgroundPath.isEmpty()) {
        return;
    }
    
    // Check if the last background file still exists
    if (QFileInfo::exists(m_lastBackgroundPath)) {
        editor->setBackgroundMedia(m_lastBackgroundPath);
    }
}

void MainWindow::performFileSearch(const QString &searchTerm)
{
    if (m_currentFolder.isEmpty() || searchTerm.isEmpty()) {
        return;
    }
    
    // Create a simple search results dialog
    QDialog *searchDialog = new QDialog(this);
    searchDialog->setWindowTitle(QString("Search Results for: %1").arg(searchTerm));
    searchDialog->resize(600, 400);
    
    QVBoxLayout *layout = new QVBoxLayout(searchDialog);
    
    QLabel *infoLabel = new QLabel(QString("Searching for '%1' in %2...").arg(searchTerm, m_currentFolder));
    layout->addWidget(infoLabel);
    
    QTextEdit *resultsEdit = new QTextEdit();
    resultsEdit->setReadOnly(true);
    resultsEdit->setStyleSheet(
        "QTextEdit {"
        "    background-color: #1e1e1e;"
        "    color: #cccccc;"
        "    font-family: 'Consolas', monospace;"
        "    font-size: 12px;"
        "}"
    );
    layout->addWidget(resultsEdit);
    
    QPushButton *closeButton = new QPushButton("Close");
    connect(closeButton, &QPushButton::clicked, searchDialog, &QDialog::accept);
    layout->addWidget(closeButton);
    
    // Perform the search in a separate thread (simple version)
    QDir searchDir(m_currentFolder);
    QStringList filters;
    filters << "*.cpp" << "*.h" << "*.c" << "*.hpp" << "*.cc" << "*.cxx"
            << "*.py" << "*.js" << "*.ts" << "*.html" << "*.css" << "*.json"
            << "*.xml" << "*.txt" << "*.md" << "*.cmake" << "*.pro" << "*.pri";
    
    QFileInfoList files = searchDir.entryInfoList(filters, QDir::Files, QDir::Name);
    
    QString results;
    int matchCount = 0;
    
    for (const QFileInfo &fileInfo : files) {
        QFile file(fileInfo.absoluteFilePath());
        if (file.open(QIODevice::ReadOnly | QIODevice::Text)) {
            QTextStream stream(&file);
            QString content = stream.readAll();
            file.close();
            
            QStringList lines = content.split('\n');
            for (int i = 0; i < lines.size(); ++i) {
                if (lines[i].contains(searchTerm, Qt::CaseInsensitive)) {
                    results += QString("%1:%2: %3\n")
                        .arg(fileInfo.fileName())
                        .arg(i + 1)
                        .arg(lines[i].trimmed());
                    matchCount++;
                }
            }
        }
    }
    
    if (matchCount == 0) {
        resultsEdit->setText("No matches found.");
    } else {
        resultsEdit->setText(QString("Found %1 matches:\n\n%2").arg(matchCount).arg(results));
    }
    
    infoLabel->setText(QString("Search completed. Found %1 matches for '%2'").arg(matchCount).arg(searchTerm));
    
    searchDialog->show();
}

void MainWindow::mousePressEvent(QMouseEvent *event)
{
    if (event->button() == Qt::LeftButton && m_titleBar && m_titleBar->geometry().contains(event->pos())) {
        // Check if click is not on window control buttons
        QPoint relativePos = event->pos() - m_titleBar->pos();
        if (relativePos.x() < m_titleBar->width() - 90) { // 90px for 3 buttons
            m_dragging = true;
            m_dragPosition = event->globalPosition().toPoint() - frameGeometry().topLeft();
            event->accept();
        }
    }
}

void MainWindow::mouseMoveEvent(QMouseEvent *event)
{
    if (m_dragging && (event->buttons() & Qt::LeftButton)) {
        move(event->globalPosition().toPoint() - m_dragPosition);
        event->accept();
    }
}

void MainWindow::mouseReleaseEvent(QMouseEvent *event)
{
    if (event->button() == Qt::LeftButton) {
        m_dragging = false;
        event->accept();
    }
}

void MainWindow::setInitialDirectory(const QString &path)
{
    if (!path.isEmpty() && QDir(path).exists()) {
        m_currentFolder = QDir(path).absolutePath();
        
        // Set the file explorer to the new path
        if (m_fileExplorer) {
            m_fileExplorer->setRootPath(m_currentFolder);
        }
        
        // Update terminal directory to the new workspace folder
        if (m_terminal) {
            m_terminal->setWorkspaceDirectory(m_currentFolder);
        }
        
        // Update status bar
        if (m_statusBar) {
            m_statusBar->showMessage(QString("Opened folder: %1").arg(m_currentFolder));
        }
        
        // Save the folder
        QSettings settings;
        settings.setValue("lastFolder", m_currentFolder);
    }
}

void MainWindow::showFindDialog()
{
    CodeEditor *currentEditor = qobject_cast<CodeEditor*>(m_editorTabs->currentWidget());
    if (!currentEditor) {
        return; // No editor open
    }
    
    if (!m_findDialog) {
        m_findDialog = new FindDialog(currentEditor, this);
    } else {
        // Update the dialog to use the current editor
        m_findDialog->deleteLater();
        m_findDialog = new FindDialog(currentEditor, this);
    }
    
    m_findDialog->show();
    m_findDialog->raise();
    m_findDialog->activateWindow();
}

void MainWindow::showFindAndReplaceDialog()
{
    CodeEditor *currentEditor = qobject_cast<CodeEditor*>(m_editorTabs->currentWidget());
    if (!currentEditor) {
        return; // No editor open
    }
    
    if (!m_findDialog) {
        m_findDialog = new FindDialog(currentEditor, this);
    } else {
        // Update the dialog to use the current editor
        m_findDialog->deleteLater();
        m_findDialog = new FindDialog(currentEditor, this);
    }
    
    // Enable replace mode
    m_findDialog->setReplaceMode(true);
    
    m_findDialog->show();
    m_findDialog->raise();
    m_findDialog->activateWindow();
}

bool MainWindow::isImageFile(const QString &filePath)
{
    QFileInfo fileInfo(filePath);
    QString suffix = fileInfo.suffix().toLower();
    
    // Check for supported image formats (same as in CodeEditor)
    return (suffix == "jpg" || suffix == "jpeg" || suffix == "png" || 
            suffix == "bmp" || suffix == "tiff" || suffix == "gif" || suffix == "webp");
}

void MainWindow::openImageInViewer(const QString &filePath)
{
    QFileInfo fileInfo(filePath);
    QString suffix = fileInfo.suffix().toLower();
    
    // Check if image viewer tab is already open for this file
    for (int i = 0; i < m_editorTabs->count(); ++i) {
        QWidget *widget = m_editorTabs->widget(i);
        if (widget->property("imageFilePath").toString() == filePath) {
            m_editorTabs->setCurrentIndex(i);
            return;
        }
    }
    
    // Create a scroll area for the image
    QScrollArea *scrollArea = new QScrollArea();
    scrollArea->setAlignment(Qt::AlignCenter);
    scrollArea->setProperty("imageFilePath", filePath); // Store file path for comparison
    
    // Create the main widget to hold everything
    QWidget *imageWidget = new QWidget();
    QVBoxLayout *layout = new QVBoxLayout(imageWidget);
    
    // Create image label
    QLabel *imageLabel = new QLabel();
    imageLabel->setAlignment(Qt::AlignCenter);
    imageLabel->setStyleSheet("background-color: #2d2d2d; border: 1px solid #555;");
    
    // Handle animated images (GIF, WebP) vs static images
    if (suffix == "gif" || suffix == "webp") {
        QMovie *movie = new QMovie(filePath);
        if (movie->isValid()) {
            imageLabel->setMovie(movie);
            movie->start();
        } else {
            imageLabel->setText("Cannot load animated image");
            delete movie;
        }
    } else {
        QPixmap pixmap(filePath);
        if (!pixmap.isNull()) {
            // Scale image to fit nicely, but not larger than original size
            int maxWidth = 800;
            int maxHeight = 600;
            if (pixmap.width() > maxWidth || pixmap.height() > maxHeight) {
                pixmap = pixmap.scaled(maxWidth, maxHeight, Qt::KeepAspectRatio, Qt::SmoothTransformation);
            }
            imageLabel->setPixmap(pixmap);
        } else {
            imageLabel->setText("Cannot load image");
        }
    }
    
    // Add image info
    QLabel *infoLabel = new QLabel();
    infoLabel->setAlignment(Qt::AlignCenter);
    infoLabel->setStyleSheet("color: #888; font-size: 12px; padding: 10px;");
    
    QString info = QString("File: %1<br>Size: %2 x %3 pixels<br>Format: %4")
                    .arg(fileInfo.fileName())
                    .arg(QPixmap(filePath).width())
                    .arg(QPixmap(filePath).height())
                    .arg(suffix.toUpper());
    infoLabel->setText(info);
    
    // Add a button to set as background
    QPushButton *setBackgroundBtn = new QPushButton("Set as Background");
    setBackgroundBtn->setStyleSheet(
        "QPushButton {"
        "    background-color: #0e639c;"
        "    color: white;"
        "    border: none;"
        "    border-radius: 4px;"
        "    padding: 8px 16px;"
        "    font-weight: bold;"
        "}"
        "QPushButton:hover {"
        "    background-color: #1177bb;"
        "}"
        "QPushButton:pressed {"
        "    background-color: #0d5a8a;"
        "}"
    );
    
    // Connect button to set background function
    connect(setBackgroundBtn, &QPushButton::clicked, [this, filePath]() {
        // Get current editor and set background
        CodeEditor *currentEditor = qobject_cast<CodeEditor*>(m_editorTabs->currentWidget());
        if (currentEditor) {
            currentEditor->setBackgroundMedia(filePath);
            m_lastBackgroundPath = filePath;
            
            // Save background for the current file
            QSettings settings;
            settings.setValue(QString("backgrounds/%1").arg(currentEditor->filePath()), filePath);
            
            m_statusBar->showMessage(QString("Set background: %1").arg(QFileInfo(filePath).fileName()));
        }
    });
    
    // Layout the components
    layout->addWidget(imageLabel);
    layout->addWidget(infoLabel);
    layout->addWidget(setBackgroundBtn);
    layout->setAlignment(setBackgroundBtn, Qt::AlignCenter);
    
    scrollArea->setWidget(imageWidget);
    scrollArea->setWidgetResizable(true);
    
    // Add to tabs
    int index = m_editorTabs->addTab(scrollArea, fileInfo.fileName() + " 📷");
    m_editorTabs->setCurrentIndex(index);
    
    m_statusBar->showMessage(QString("Viewing image: %1").arg(filePath));
    
    // Update Discord Rich Presence
    if (m_discordRPC) {
        m_discordRPC->onFileOpened(filePath);
    }
}
