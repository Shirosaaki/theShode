#include "FindDialog.h"
#include "CodeEditor.h"
#include <QTextDocument>
#include <QTextCursor>
#include <QTextEdit>
#include <QApplication>
#include <QMessageBox>
#include <QRegularExpression>

FindDialog::FindDialog(CodeEditor *editor, QWidget *parent)
    : QDialog(parent)
    , m_editor(editor)
    , m_currentMatch(-1)
    , m_totalMatches(0)
    , m_isReplaceMode(false)
{
    setWindowTitle("Find and Replace");
    setModal(false);
    setWindowFlags(windowFlags() & ~Qt::WindowContextHelpButtonHint);
    
    setupUI();
    setupConnections();
    
    // Set minimum size
    setMinimumSize(400, 150);
    resize(500, 200);
}

void FindDialog::setupUI()
{
    QVBoxLayout *mainLayout = new QVBoxLayout(this);
    
    // Search section
    QHBoxLayout *searchLayout = new QHBoxLayout();
    searchLayout->addWidget(new QLabel("Find:"));
    m_searchLineEdit = new QLineEdit();
    m_searchLineEdit->setPlaceholderText("Enter search text...");
    searchLayout->addWidget(m_searchLineEdit);
    mainLayout->addLayout(searchLayout);
    
    // Replace section (initially hidden)
    m_replaceLayout = new QHBoxLayout();
    m_replaceLabel = new QLabel("Replace:");
    m_replaceLayout->addWidget(m_replaceLabel);
    m_replaceLineEdit = new QLineEdit();
    m_replaceLineEdit->setPlaceholderText("Enter replacement text...");
    m_replaceLayout->addWidget(m_replaceLineEdit);
    mainLayout->addLayout(m_replaceLayout);
    
    // Options section
    QHBoxLayout *optionsLayout = new QHBoxLayout();
    m_caseSensitiveCheckBox = new QCheckBox("Case sensitive");
    m_wholeWordsCheckBox = new QCheckBox("Whole words");
    m_regexCheckBox = new QCheckBox("Regular expression");
    m_replaceModeCheckBox = new QCheckBox("Replace mode");
    
    optionsLayout->addWidget(m_caseSensitiveCheckBox);
    optionsLayout->addWidget(m_wholeWordsCheckBox);
    optionsLayout->addWidget(m_regexCheckBox);
    optionsLayout->addStretch();
    optionsLayout->addWidget(m_replaceModeCheckBox);
    mainLayout->addLayout(optionsLayout);
    
    // Results label
    m_resultLabel = new QLabel();
    m_resultLabel->setStyleSheet("color: #666666; font-size: 11px;");
    mainLayout->addWidget(m_resultLabel);
    
    // Buttons section
    QHBoxLayout *buttonsLayout = new QHBoxLayout();
    m_findPreviousButton = new QPushButton("Find Previous");
    m_findNextButton = new QPushButton("Find Next");
    m_replaceButton = new QPushButton("Replace");
    m_replaceAllButton = new QPushButton("Replace All");
    m_closeButton = new QPushButton("Close");
    
    buttonsLayout->addWidget(m_findPreviousButton);
    buttonsLayout->addWidget(m_findNextButton);
    buttonsLayout->addWidget(m_replaceButton);
    buttonsLayout->addWidget(m_replaceAllButton);
    buttonsLayout->addStretch();
    buttonsLayout->addWidget(m_closeButton);
    mainLayout->addLayout(buttonsLayout);
    
    // Initially hide replace elements
    m_replaceLineEdit->setVisible(false);
    m_replaceLabel->setVisible(false);
    m_replaceButton->setVisible(false);
    m_replaceAllButton->setVisible(false);
    
    updateButtons();
}

void FindDialog::setupConnections()
{
    connect(m_searchLineEdit, &QLineEdit::textChanged, this, &FindDialog::onSearchTextChanged);
    connect(m_searchLineEdit, &QLineEdit::returnPressed, this, &FindDialog::findNext);
    connect(m_replaceLineEdit, &QLineEdit::returnPressed, this, &FindDialog::replace);
    
    connect(m_findNextButton, &QPushButton::clicked, this, &FindDialog::findNext);
    connect(m_findPreviousButton, &QPushButton::clicked, this, &FindDialog::findPrevious);
    connect(m_replaceButton, &QPushButton::clicked, this, &FindDialog::replace);
    connect(m_replaceAllButton, &QPushButton::clicked, this, &FindDialog::replaceAll);
    connect(m_closeButton, &QPushButton::clicked, this, &QDialog::hide);
    
    connect(m_caseSensitiveCheckBox, &QCheckBox::toggled, this, &FindDialog::onSearchTextChanged);
    connect(m_wholeWordsCheckBox, &QCheckBox::toggled, this, &FindDialog::onSearchTextChanged);
    connect(m_regexCheckBox, &QCheckBox::toggled, this, &FindDialog::onSearchTextChanged);
    connect(m_replaceModeCheckBox, &QCheckBox::toggled, this, &FindDialog::onReplaceMode);
}

void FindDialog::setSearchText(const QString &text)
{
    m_searchLineEdit->setText(text);
    m_searchLineEdit->selectAll();
}

QString FindDialog::searchText() const
{
    return m_searchLineEdit->text();
}

bool FindDialog::isCaseSensitive() const
{
    return m_caseSensitiveCheckBox->isChecked();
}

bool FindDialog::isWholeWords() const
{
    return m_wholeWordsCheckBox->isChecked();
}

bool FindDialog::isRegularExpression() const
{
    return m_regexCheckBox->isChecked();
}

void FindDialog::setReplaceMode(bool enabled)
{
    m_replaceModeCheckBox->setChecked(enabled);
    onReplaceMode(enabled);
}

void FindDialog::show()
{
    // Get selected text from editor if any
    if (m_editor && m_editor->textCursor().hasSelection()) {
        QString selectedText = m_editor->textCursor().selectedText();
        if (!selectedText.isEmpty() && !selectedText.contains('\n')) {
            setSearchText(selectedText);
        }
    }
    
    QDialog::show();
    m_searchLineEdit->setFocus();
    m_searchLineEdit->selectAll();
}

void FindDialog::onSearchTextChanged()
{
    clearHighlights();
    m_matches.clear();
    m_currentMatch = -1;
    m_totalMatches = 0;
    
    updateButtons();
    
    if (searchText().isEmpty()) {
        m_resultLabel->setText("");
        return;
    }
    
    highlightAllMatches();
    
    if (m_totalMatches > 0) {
        m_resultLabel->setText(QString("%1 matches found").arg(m_totalMatches));
        // Move to first match
        m_currentMatch = 0;
        if (!m_matches.isEmpty()) {
            m_editor->setTextCursor(m_matches[0]);
        }
    } else {
        m_resultLabel->setText("No matches found");
    }
}

void FindDialog::onReplaceMode(bool enabled)
{
    m_isReplaceMode = enabled;
    
    // Show/hide replace elements
    m_replaceLineEdit->setVisible(enabled);
    m_replaceLabel->setVisible(enabled);
    m_replaceButton->setVisible(enabled);
    m_replaceAllButton->setVisible(enabled);
    
    // Adjust dialog size
    if (enabled) {
        resize(width(), 250);
    } else {
        resize(width(), 200);
    }
}

void FindDialog::updateButtons()
{
    bool hasText = !searchText().isEmpty();
    bool hasMatches = m_totalMatches > 0;
    
    // Enable Find Next/Previous if there's text to search for (even if no current matches)
    m_findNextButton->setEnabled(hasText);
    m_findPreviousButton->setEnabled(hasText);
    m_replaceButton->setEnabled(hasMatches && m_isReplaceMode);
    m_replaceAllButton->setEnabled(hasMatches && m_isReplaceMode);
}

void FindDialog::findNext()
{
    performSearch(true);
}

void FindDialog::findPrevious()
{
    performSearch(false);
}

void FindDialog::performSearch(bool forward)
{
    // If no matches exist, trigger a search first
    if (m_matches.isEmpty() && !searchText().isEmpty()) {
        highlightAllMatches();
        if (m_totalMatches > 0) {
            m_currentMatch = 0;
            m_editor->setTextCursor(m_matches[0]);
            m_resultLabel->setText(QString("Match %1 of %2").arg(m_currentMatch + 1).arg(m_totalMatches));
        }
        return;
    }
    
    if (m_matches.isEmpty()) {
        return;
    }
    
    if (forward) {
        m_currentMatch = (m_currentMatch + 1) % m_totalMatches;
    } else {
        m_currentMatch = (m_currentMatch - 1 + m_totalMatches) % m_totalMatches;
    }
    
    m_editor->setTextCursor(m_matches[m_currentMatch]);
    m_resultLabel->setText(QString("Match %1 of %2").arg(m_currentMatch + 1).arg(m_totalMatches));
}

void FindDialog::highlightAllMatches()
{
    if (!m_editor || searchText().isEmpty()) {
        return;
    }
    
    QTextDocument *document = m_editor->document();
    QTextCursor cursor(document);
    
    // Prepare search flags
    QTextDocument::FindFlags flags;
    if (isCaseSensitive()) {
        flags |= QTextDocument::FindCaseSensitively;
    }
    if (isWholeWords()) {
        flags |= QTextDocument::FindWholeWords;
    }
    
    m_matches.clear();
    m_totalMatches = 0;
    
    if (isRegularExpression()) {
        // Use regular expression search
        QRegularExpression regex(searchText());
        if (!isCaseSensitive()) {
            regex.setPatternOptions(QRegularExpression::CaseInsensitiveOption);
        }
        
        if (regex.isValid()) {
            cursor = document->find(regex, cursor);
            while (!cursor.isNull()) {
                m_matches.append(cursor);
                m_totalMatches++;
                cursor = document->find(regex, cursor);
            }
        }
    } else {
        // Use plain text search
        cursor = document->find(searchText(), cursor, flags);
        while (!cursor.isNull()) {
            m_matches.append(cursor);
            m_totalMatches++;
            cursor = document->find(searchText(), cursor, flags);
        }
    }
    
    // Highlight all matches
    QList<QTextEdit::ExtraSelection> extraSelections;
    for (const QTextCursor &match : m_matches) {
        QTextEdit::ExtraSelection selection;
        selection.cursor = match;
        
        QColor highlightColor = QColor(255, 255, 0, 100); // Yellow with transparency
        selection.format.setBackground(highlightColor);
        extraSelections.append(selection);
    }
    
    m_editor->setExtraSelections(extraSelections);
}

void FindDialog::clearHighlights()
{
    if (m_editor) {
        // Keep current line highlight only
        QList<QTextEdit::ExtraSelection> extraSelections;
        
        // Re-add current line highlight
        if (!m_editor->isReadOnly()) {
            QTextEdit::ExtraSelection selection;
            QColor lineColor = QColor(Qt::yellow).lighter(160);
            lineColor.setAlpha(50);
            selection.format.setBackground(lineColor);
            selection.format.setProperty(QTextFormat::FullWidthSelection, true);
            selection.cursor = m_editor->textCursor();
            selection.cursor.clearSelection();
            extraSelections.append(selection);
        }
        
        m_editor->setExtraSelections(extraSelections);
    }
}

void FindDialog::replace()
{
    if (m_currentMatch < 0 || m_currentMatch >= m_matches.size()) {
        return;
    }
    
    QTextCursor cursor = m_matches[m_currentMatch];
    cursor.insertText(m_replaceLineEdit->text());
    
    // Refresh search after replacement
    onSearchTextChanged();
}

void FindDialog::replaceAll()
{
    if (m_matches.isEmpty()) {
        return;
    }
    
    int replacements = m_matches.size();
    QString replaceText = m_replaceLineEdit->text();
    
    // Replace from last to first to avoid position shifts
    for (int i = m_matches.size() - 1; i >= 0; --i) {
        QTextCursor cursor = m_matches[i];
        cursor.insertText(replaceText);
    }
    
    // Refresh search
    onSearchTextChanged();
    
    QMessageBox::information(this, "Replace All", 
                           QString("Replaced %1 occurrences.").arg(replacements));
}

void FindDialog::keyPressEvent(QKeyEvent *event)
{
    if (event->key() == Qt::Key_Escape) {
        hide();
        return;
    }
    
    if (event->key() == Qt::Key_F3) {
        if (event->modifiers() & Qt::ShiftModifier) {
            findPrevious();
        } else {
            findNext();
        }
        return;
    }
    
    QDialog::keyPressEvent(event);
}
