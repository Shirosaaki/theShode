#include "FileExplorer.h"
#include <QDir>
#include <QFile>
#include <QFileInfo>

FileExplorer::FileExplorer(QWidget *parent)
    : QWidget(parent)
    , m_treeView(nullptr)
    , m_model(nullptr)
    , m_layout(nullptr)
    , m_folderLabel(nullptr)
    , m_headerWidget(nullptr)
    , m_searchWidget(nullptr)
    , m_searchEdit(nullptr)
    , m_searchButton(nullptr)
    , m_gitWidget(nullptr)
    , m_gitAddButton(nullptr)
    , m_gitCommitButton(nullptr)
    , m_gitPushButton(nullptr)
    , m_gitRefreshButton(nullptr)
    , m_contextMenu(nullptr)
{
    setWindowTitle("File Explorer");
    
    // Create layout
    m_layout = new QVBoxLayout(this);
    m_layout->setContentsMargins(5, 5, 5, 5);
    m_layout->setSpacing(5);
    
    // Create header with folder name
    createHeader();
    
    // Create search bar
    createSearchBar();
    
    // Create git controls
    createGitControls();
    
    // Create file system model
    m_model = new QFileSystemModel(this);
    m_model->setRootPath(QDir::homePath());
    m_currentPath = QDir::homePath();
    
    // Create tree view
    m_treeView = new QTreeView(this);
    m_treeView->setModel(m_model);
    m_treeView->setRootIndex(m_model->index(QDir::homePath()));
    
    // Configure tree view
    m_treeView->setAnimated(true);
    m_treeView->setIndentation(20);
    m_treeView->setSortingEnabled(true);
    m_treeView->sortByColumn(0, Qt::AscendingOrder);
    
    // Hide unnecessary columns
    m_treeView->hideColumn(1); // Size
    m_treeView->hideColumn(2); // Type
    m_treeView->hideColumn(3); // Date Modified
    
    // Set header
    m_treeView->header()->setStretchLastSection(false);
    m_treeView->header()->setSectionResizeMode(0, QHeaderView::Stretch);
    
    // Enable context menu
    m_treeView->setContextMenuPolicy(Qt::CustomContextMenu);
    
    // Add to layout
    m_layout->addWidget(m_treeView);
    
    // Create context menu
    createContextMenu();
    
    // Connect signals
    connect(m_treeView, &QTreeView::doubleClicked, this, &FileExplorer::onItemDoubleClicked);
    connect(m_treeView, &QTreeView::customContextMenuRequested, this, &FileExplorer::showContextMenu);
}

void FileExplorer::createContextMenu()
{
    m_contextMenu = new QMenu(this);
    
    m_newFileAction = new QAction("New File", this);
    m_newFileAction->setIcon(QIcon(":/icons/new-file.png"));
    connect(m_newFileAction, &QAction::triggered, this, &FileExplorer::createNewFileAction);
    
    m_newFolderAction = new QAction("New Folder", this);
    m_newFolderAction->setIcon(QIcon(":/icons/new-folder.png"));
    connect(m_newFolderAction, &QAction::triggered, this, &FileExplorer::createNewFolderAction);
    
    m_deleteAction = new QAction("Delete", this);
    m_deleteAction->setIcon(QIcon(":/icons/delete.png"));
    connect(m_deleteAction, &QAction::triggered, this, &FileExplorer::deleteItemAction);
    
    m_renameAction = new QAction("Rename", this);
    m_renameAction->setIcon(QIcon(":/icons/rename.png"));
    connect(m_renameAction, &QAction::triggered, this, &FileExplorer::renameItemAction);
    
    m_contextMenu->addAction(m_newFileAction);
    m_contextMenu->addAction(m_newFolderAction);
    m_contextMenu->addSeparator();
    m_contextMenu->addAction(m_renameAction);
    m_contextMenu->addAction(m_deleteAction);
}

void FileExplorer::setRootPath(const QString &path)
{
    m_model->setRootPath(path);
    m_treeView->setRootIndex(m_model->index(path));
    m_currentPath = path;
    
    // Update header with folder name
    QFileInfo pathInfo(path);
    m_folderLabel->setText(pathInfo.fileName().isEmpty() ? path : pathInfo.fileName());
    
    // Update git controls visibility
    m_gitWidget->setVisible(isGitRepository());
}

QString FileExplorer::rootPath() const
{
    return m_model->rootPath();
}

void FileExplorer::onItemDoubleClicked(const QModelIndex &index)
{
    QString filePath = m_model->filePath(index);
    QFileInfo fileInfo(filePath);
    
    if (fileInfo.isFile()) {
        emit fileDoubleClicked(filePath);
    }
}

void FileExplorer::showContextMenu(const QPoint &point)
{
    QModelIndex index = m_treeView->indexAt(point);
    m_contextMenuIndex = index;
    
    if (index.isValid()) {
        QFileInfo fileInfo(m_model->filePath(index));
        
        // Show different menu options based on whether it's a file or folder
        m_deleteAction->setEnabled(true);
        m_renameAction->setEnabled(true);
        
        if (fileInfo.isDir()) {
            m_newFileAction->setEnabled(true);
            m_newFolderAction->setEnabled(true);
        } else {
            m_newFileAction->setEnabled(false);
            m_newFolderAction->setEnabled(false);
        }
    } else {
        // Clicked on empty space - only allow creating new items if we have a root
        QString rootPath = m_model->rootPath();
        bool hasRoot = !rootPath.isEmpty() && rootPath != "/";
        
        m_newFileAction->setEnabled(hasRoot);
        m_newFolderAction->setEnabled(hasRoot);
        m_deleteAction->setEnabled(false);
        m_renameAction->setEnabled(false);
    }
    
    m_contextMenu->exec(m_treeView->mapToGlobal(point));
}

void FileExplorer::createNewFileAction()
{
    QString parentPath;
    
    if (m_contextMenuIndex.isValid()) {
        QFileInfo fileInfo(m_model->filePath(m_contextMenuIndex));
        if (fileInfo.isDir()) {
            parentPath = fileInfo.absoluteFilePath();
        } else {
            parentPath = fileInfo.absolutePath();
        }
    } else {
        parentPath = m_model->rootPath();
    }
    
    bool ok;
    QString fileName = QInputDialog::getText(this, "New File", "File name:", QLineEdit::Normal, "untitled.txt", &ok);
    
    if (ok && !fileName.isEmpty()) {
        QString filePath = QDir(parentPath).absoluteFilePath(fileName);
        emit createNewFile(filePath);
    }
}

void FileExplorer::createNewFolderAction()
{
    QString parentPath;
    
    if (m_contextMenuIndex.isValid()) {
        QFileInfo fileInfo(m_model->filePath(m_contextMenuIndex));
        if (fileInfo.isDir()) {
            parentPath = fileInfo.absoluteFilePath();
        } else {
            parentPath = fileInfo.absolutePath();
        }
    } else {
        parentPath = m_model->rootPath();
    }
    
    bool ok;
    QString folderName = QInputDialog::getText(this, "New Folder", "Folder name:", QLineEdit::Normal, "New Folder", &ok);
    
    if (ok && !folderName.isEmpty()) {
        QString folderPath = QDir(parentPath).absoluteFilePath(folderName);
        emit createNewFolder(folderPath);
    }
}

void FileExplorer::deleteItemAction()
{
    if (!m_contextMenuIndex.isValid()) {
        return;
    }
    
    QString filePath = m_model->filePath(m_contextMenuIndex);
    QFileInfo fileInfo(filePath);
    
    QString message = QString("Are you sure you want to delete '%1'?").arg(fileInfo.fileName());
    int ret = QMessageBox::warning(this, "Delete", message, QMessageBox::Yes | QMessageBox::No);
    
    if (ret == QMessageBox::Yes) {
        if (fileInfo.isDir()) {
            QDir dir(filePath);
            if (!dir.removeRecursively()) {
                QMessageBox::critical(this, "Error", "Could not delete folder.");
            }
        } else {
            QFile file(filePath);
            if (!file.remove()) {
                QMessageBox::critical(this, "Error", "Could not delete file.");
            }
        }
    }
}

void FileExplorer::renameItemAction()
{
    if (!m_contextMenuIndex.isValid()) {
        return;
    }
    
    QString filePath = m_model->filePath(m_contextMenuIndex);
    QFileInfo fileInfo(filePath);
    
    bool ok;
    QString newName = QInputDialog::getText(this, "Rename", "New name:", QLineEdit::Normal, fileInfo.fileName(), &ok);
    
    if (ok && !newName.isEmpty() && newName != fileInfo.fileName()) {
        QString newPath = QDir(fileInfo.absolutePath()).absoluteFilePath(newName);
        QFile file(filePath);
        if (!file.rename(newPath)) {
            QMessageBox::critical(this, "Error", "Could not rename item.");
        }
    }
}

void FileExplorer::createHeader()
{
    m_headerWidget = new QWidget(this);
    QHBoxLayout *headerLayout = new QHBoxLayout(m_headerWidget);
    headerLayout->setContentsMargins(0, 0, 0, 0);
    
    m_folderLabel = new QLabel("Explorer", this);
    QFont font = m_folderLabel->font();
    font.setBold(true);
    font.setPointSize(font.pointSize() + 1);
    m_folderLabel->setFont(font);
    m_folderLabel->setStyleSheet("color: #cccccc; padding: 5px;");
    
    headerLayout->addWidget(m_folderLabel);
    headerLayout->addStretch();
    
    m_layout->addWidget(m_headerWidget);
}

void FileExplorer::createSearchBar()
{
    m_searchWidget = new QWidget(this);
    QHBoxLayout *searchLayout = new QHBoxLayout(m_searchWidget);
    searchLayout->setContentsMargins(0, 0, 0, 0);
    
    m_searchEdit = new QLineEdit(this);
    m_searchEdit->setPlaceholderText("Search in files...");
    m_searchEdit->setStyleSheet(
        "QLineEdit {"
        "    background-color: #3c3c3c;"
        "    color: white;"
        "    border: 1px solid #555;"
        "    border-radius: 3px;"
        "    padding: 4px;"
        "}"
    );
    
    m_searchButton = new QPushButton("🔍", this);
    m_searchButton->setFixedSize(28, 28);
    m_searchButton->setStyleSheet(
        "QPushButton {"
        "    background-color: #0e639c;"
        "    color: white;"
        "    border: none;"
        "    border-radius: 3px;"
        "}"
        "QPushButton:hover {"
        "    background-color: #1177bb;"
        "}"
    );
    
    searchLayout->addWidget(m_searchEdit);
    searchLayout->addWidget(m_searchButton);
    
    connect(m_searchEdit, &QLineEdit::returnPressed, this, &FileExplorer::performSearch);
    connect(m_searchButton, &QPushButton::clicked, this, &FileExplorer::performSearch);
    
    m_layout->addWidget(m_searchWidget);
}

void FileExplorer::createGitControls()
{
    m_gitWidget = new QWidget(this);
    QHBoxLayout *gitLayout = new QHBoxLayout(m_gitWidget);
    gitLayout->setContentsMargins(0, 0, 0, 0);
    
    QString buttonStyle = 
        "QPushButton {"
        "    background-color: #2d2d2d;"
        "    color: white;"
        "    border: 1px solid #555;"
        "    border-radius: 3px;"
        "    padding: 4px 8px;"
        "    font-size: 11px;"
        "}"
        "QPushButton:hover {"
        "    background-color: #404040;"
        "}"
        "QPushButton:pressed {"
        "    background-color: #1e1e1e;"
        "}";
    
    m_gitAddButton = new QPushButton("Add", this);
    m_gitAddButton->setStyleSheet(buttonStyle);
    m_gitAddButton->setToolTip("Git add all changes");
    
    m_gitCommitButton = new QPushButton("Commit", this);
    m_gitCommitButton->setStyleSheet(buttonStyle);
    m_gitCommitButton->setToolTip("Git commit");
    
    m_gitPushButton = new QPushButton("Push", this);
    m_gitPushButton->setStyleSheet(buttonStyle);
    m_gitPushButton->setToolTip("Git push");
    
    m_gitRefreshButton = new QPushButton("↻", this);
    m_gitRefreshButton->setStyleSheet(buttonStyle);
    m_gitRefreshButton->setToolTip("Refresh git status");
    m_gitRefreshButton->setFixedSize(28, 28);
    
    gitLayout->addWidget(m_gitAddButton);
    gitLayout->addWidget(m_gitCommitButton);
    gitLayout->addWidget(m_gitPushButton);
    gitLayout->addWidget(m_gitRefreshButton);
    gitLayout->addStretch();
    
    connect(m_gitAddButton, &QPushButton::clicked, this, &FileExplorer::gitAdd);
    connect(m_gitCommitButton, &QPushButton::clicked, this, &FileExplorer::gitCommit);
    connect(m_gitPushButton, &QPushButton::clicked, this, &FileExplorer::gitPush);
    connect(m_gitRefreshButton, &QPushButton::clicked, this, &FileExplorer::refreshGitStatus);
    
    m_gitWidget->setVisible(false); // Initially hidden
    m_layout->addWidget(m_gitWidget);
}

void FileExplorer::performSearch()
{
    QString searchTerm = m_searchEdit->text().trimmed();
    if (!searchTerm.isEmpty()) {
        emit searchRequested(searchTerm);
    }
}

void FileExplorer::gitAdd()
{
    if (!isGitRepository()) return;
    
    QProcess *process = new QProcess(this);
    process->setWorkingDirectory(m_currentPath);
    
    connect(process, QOverload<int, QProcess::ExitStatus>::of(&QProcess::finished),
            [this, process](int exitCode, QProcess::ExitStatus exitStatus) {
                if (exitCode == 0) {
                    QMessageBox::information(this, "Git", "Successfully added all changes.");
                } else {
                    QMessageBox::warning(this, "Git Error", 
                        QString("Git add failed:\n%1").arg(QString::fromUtf8(process->readAllStandardError())));
                }
                process->deleteLater();
            });
    
    process->start("git", QStringList() << "add" << ".");
}

void FileExplorer::gitCommit()
{
    if (!isGitRepository()) return;
    
    bool ok;
    QString message = QInputDialog::getText(this, "Git Commit", 
                                          "Commit message:", QLineEdit::Normal, "", &ok);
    
    if (ok && !message.isEmpty()) {
        QProcess *process = new QProcess(this);
        process->setWorkingDirectory(m_currentPath);
        
        connect(process, QOverload<int, QProcess::ExitStatus>::of(&QProcess::finished),
                [this, process](int exitCode, QProcess::ExitStatus exitStatus) {
                    if (exitCode == 0) {
                        QMessageBox::information(this, "Git", "Successfully committed changes.");
                    } else {
                        QMessageBox::warning(this, "Git Error", 
                            QString("Git commit failed:\n%1").arg(QString::fromUtf8(process->readAllStandardError())));
                    }
                    process->deleteLater();
                });
        
        process->start("git", QStringList() << "commit" << "-m" << message);
    }
}

void FileExplorer::gitPush()
{
    if (!isGitRepository()) return;
    
    QProcess *process = new QProcess(this);
    process->setWorkingDirectory(m_currentPath);
    
    connect(process, QOverload<int, QProcess::ExitStatus>::of(&QProcess::finished),
            [this, process](int exitCode, QProcess::ExitStatus exitStatus) {
                if (exitCode == 0) {
                    QMessageBox::information(this, "Git", "Successfully pushed to remote.");
                } else {
                    QMessageBox::warning(this, "Git Error", 
                        QString("Git push failed:\n%1").arg(QString::fromUtf8(process->readAllStandardError())));
                }
                process->deleteLater();
            });
    
    process->start("git", QStringList() << "push");
}

void FileExplorer::refreshGitStatus()
{
    // Just update the git widget visibility for now
    m_gitWidget->setVisible(isGitRepository());
}

bool FileExplorer::isGitRepository() const
{
    if (m_currentPath.isEmpty()) return false;
    
    QDir dir(m_currentPath);
    while (dir.exists()) {
        if (dir.exists(".git")) {
            return true;
        }
        if (!dir.cdUp()) {
            break;
        }
    }
    return false;
}
