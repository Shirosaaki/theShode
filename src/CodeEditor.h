#ifndef CODEEDITOR_H
#define CODEEDITOR_H

#include <QPlainTextEdit>
#include <QTextDocument>
#include <QScrollBar>
#include <QPainter>
#include <QTextBlock>
#include <QWidget>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QComboBox>
#include <QPushButton>
#include <QFileDialog>
#include <QPixmap>
#include <QMovie>

class SyntaxHighlighter;
class LineNumberArea;

class CodeEditor : public QPlainTextEdit
{
    Q_OBJECT

public:
    explicit CodeEditor(QWidget *parent = nullptr);
    
    bool openFile(const QString &filePath);
    bool saveFile();
    bool saveAsFile();
    QString filePath() const { return m_filePath; }
    
    void lineNumberAreaPaintEvent(QPaintEvent *event);
    int lineNumberAreaWidth();
    
    void setBackgroundMedia(const QString &mediaPath);
    void clearBackgroundMedia();
    void selectBackgroundMedia();
    void clearBackground();
    QString backgroundMediaPath() const { return m_backgroundMediaPath; }

protected:
    void resizeEvent(QResizeEvent *event) override;
    void paintEvent(QPaintEvent *event) override;
    void keyPressEvent(QKeyEvent *event) override;

private slots:
    void updateLineNumberAreaWidth(int newBlockCount);
    void highlightCurrentLine();
    void updateLineNumberArea(const QRect &rect, int dy);

private:
    void setupEditor();
    void createBackgroundLabel();
    void updateBackgroundGeometry();
    
    QString m_filePath;
    LineNumberArea *m_lineNumberArea;
    SyntaxHighlighter *m_highlighter;
    
    // Background media
    QLabel *m_backgroundLabel;
    QPixmap m_backgroundImage;
    QMovie *m_backgroundMovie;
    QString m_backgroundMediaPath;
    
    bool m_hasBackgroundMedia;
};

class LineNumberArea : public QWidget
{
public:
    LineNumberArea(CodeEditor *editor) : QWidget(editor), m_codeEditor(editor) {}
    
    QSize sizeHint() const override {
        return QSize(m_codeEditor->lineNumberAreaWidth(), 0);
    }

protected:
    void paintEvent(QPaintEvent *event) override {
        m_codeEditor->lineNumberAreaPaintEvent(event);
    }

private:
    CodeEditor *m_codeEditor;
};

#endif // CODEEDITOR_H
