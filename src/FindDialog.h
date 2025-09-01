#ifndef FINDDIALOG_H
#define FINDDIALOG_H

#include <QDialog>
#include <QLineEdit>
#include <QPushButton>
#include <QCheckBox>
#include <QLabel>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QKeyEvent>

class CodeEditor;

class FindDialog : public QDialog
{
    Q_OBJECT

public:
    explicit FindDialog(CodeEditor *editor, QWidget *parent = nullptr);

    void setSearchText(const QString &text);
    QString searchText() const;
    
    bool isCaseSensitive() const;
    bool isWholeWords() const;
    bool isRegularExpression() const;
    
    void setReplaceMode(bool enabled);

public slots:
    void show();
    void findNext();
    void findPrevious();
    void replace();
    void replaceAll();

protected:
    void keyPressEvent(QKeyEvent *event) override;

private slots:
    void onSearchTextChanged();
    void onReplaceMode(bool enabled);

private:
    void setupUI();
    void setupConnections();
    void updateButtons();
    void performSearch(bool forward = true);
    void highlightAllMatches();
    void clearHighlights();
    
    CodeEditor *m_editor;
    
    // UI elements
    QLineEdit *m_searchLineEdit;
    QLineEdit *m_replaceLineEdit;
    QPushButton *m_findNextButton;
    QPushButton *m_findPreviousButton;
    QPushButton *m_replaceButton;
    QPushButton *m_replaceAllButton;
    QPushButton *m_closeButton;
    QCheckBox *m_caseSensitiveCheckBox;
    QCheckBox *m_wholeWordsCheckBox;
    QCheckBox *m_regexCheckBox;
    QCheckBox *m_replaceModeCheckBox;
    QLabel *m_resultLabel;
    QLabel *m_replaceLabel;
    QHBoxLayout *m_replaceLayout;
    
    // Search state
    int m_currentMatch;
    int m_totalMatches;
    QList<QTextCursor> m_matches;
    bool m_isReplaceMode;
};

#endif // FINDDIALOG_H
