#ifndef FILEEXPLORER_H
#define FILEEXPLORER_H

#include <QWidget>
#include <QTreeView>
#include <QFileSystemModel>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QMenu>
#include <QAction>
#include <QInputDialog>
#include <QMessageBox>
#include <QHeaderView>
#include <QLabel>
#include <QPushButton>
#include <QLineEdit>
#include <QToolButton>
#include <QProcess>

class FileExplorer : public QWidget
{
    Q_OBJECT

public:
    explicit FileExplorer(QWidget *parent = nullptr);
    
    void setRootPath(const QString &path);
    QString rootPath() const;

signals:
    void fileDoubleClicked(const QString &filePath);
    void createNewFile(const QString &filePath);
    void createNewFolder(const QString &folderPath);
    void searchRequested(const QString &searchTerm);

private slots:
    void onItemDoubleClicked(const QModelIndex &index);
    void showContextMenu(const QPoint &point);
    void createNewFileAction();
    void createNewFolderAction();
    void deleteItemAction();
    void renameItemAction();
    void performSearch();
    void gitAdd();
    void gitCommit();
    void gitPush();
    void refreshGitStatus();

private:
    void createContextMenu();
    void createHeader();
    void createSearchBar();
    void createGitControls();
    bool isGitRepository() const;
    
    QTreeView *m_treeView;
    QFileSystemModel *m_model;
    QVBoxLayout *m_layout;
    
    // Header components
    QLabel *m_folderLabel;
    QWidget *m_headerWidget;
    
    // Search components
    QWidget *m_searchWidget;
    QLineEdit *m_searchEdit;
    QPushButton *m_searchButton;
    
    // Git components
    QWidget *m_gitWidget;
    QPushButton *m_gitAddButton;
    QPushButton *m_gitCommitButton;
    QPushButton *m_gitPushButton;
    QPushButton *m_gitRefreshButton;
    
    QMenu *m_contextMenu;
    QAction *m_newFileAction;
    QAction *m_newFolderAction;
    QAction *m_deleteAction;
    QAction *m_renameAction;
    
    QModelIndex m_contextMenuIndex;
    QString m_currentPath;
};

#endif // FILEEXPLORER_H
