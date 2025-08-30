#include "CodeEditor.h"
#include "SyntaxHighlighter.h"
#include <QApplication>
#include <QFileInfo>
#include <QTextStream>
#include <QMessageBox>
#include <QFont>
#include <QFontMetrics>
#include <QScrollBar>
#include <QMimeData>
#include <QUrl>
#include <QGraphicsOpacityEffect>

CodeEditor::CodeEditor(QWidget *parent)
    : QPlainTextEdit(parent)
    , m_lineNumberArea(nullptr)
    , m_highlighter(nullptr)
    , m_backgroundLabel(nullptr)
    , m_backgroundMovie(nullptr)
    , m_hasBackgroundMedia(false)
{
    setupEditor();
    createBackgroundLabel();
}

void CodeEditor::setupEditor()
{
    // Set font
    QFont font("Consolas", 12);
    font.setFixedPitch(true);
    setFont(font);
    
    // Set tab width
    QFontMetrics metrics(font);
    setTabStopDistance(4 * metrics.horizontalAdvance(' '));
    
    // Create line number area
    m_lineNumberArea = new LineNumberArea(this);
    
    // Create syntax highlighter
    m_highlighter = new SyntaxHighlighter(document());
    
    // Connect signals
    connect(this, &CodeEditor::blockCountChanged, this, &CodeEditor::updateLineNumberAreaWidth);
    connect(this, &CodeEditor::updateRequest, this, &CodeEditor::updateLineNumberArea);
    connect(this, &CodeEditor::cursorPositionChanged, this, &CodeEditor::highlightCurrentLine);
    
    // Connect scroll bar signals to update background position
    connect(verticalScrollBar(), &QScrollBar::valueChanged, this, &CodeEditor::updateBackgroundGeometry);
    connect(horizontalScrollBar(), &QScrollBar::valueChanged, this, &CodeEditor::updateBackgroundGeometry);
    
    updateLineNumberAreaWidth(0);
    highlightCurrentLine();
    
    // Enable drag and drop
    setAcceptDrops(true);
    
    // Set word wrap
    setWordWrapMode(QTextOption::NoWrap);
    
    // Set line wrap mode
    setLineWrapMode(QPlainTextEdit::NoWrap);
}

void CodeEditor::createBackgroundLabel()
{
    // Create background label for media display
    m_backgroundLabel = new QLabel(viewport()); // Use viewport as parent
    m_backgroundLabel->setAlignment(Qt::AlignCenter);
    m_backgroundLabel->setStyleSheet(
        "QLabel {"
        "    background: transparent;"
        "    border: none;"
        "}"
    );
    m_backgroundLabel->setAttribute(Qt::WA_TransparentForMouseEvents);
    m_backgroundLabel->setScaledContents(true); // Enable scaling
    m_backgroundLabel->hide(); // Initially hidden
    m_backgroundLabel->lower();
}

bool CodeEditor::openFile(const QString &filePath)
{
    QFile file(filePath);
    if (!file.open(QIODevice::ReadOnly | QIODevice::Text)) {
        return false;
    }
    
    QTextStream in(&file);
    QString content = in.readAll();
    file.close();
    
    setPlainText(content);
    m_filePath = filePath;
    
    // Set syntax highlighting based on file extension
    QFileInfo fileInfo(filePath);
    m_highlighter->setFileExtension(fileInfo.suffix());
    
    document()->setModified(false);
    
    return true;
}

bool CodeEditor::saveFile()
{
    if (m_filePath.isEmpty()) {
        return saveAsFile();
    }
    
    QFile file(m_filePath);
    if (!file.open(QIODevice::WriteOnly | QIODevice::Text)) {
        QMessageBox::warning(this, "Error", QString("Could not save file: %1").arg(m_filePath));
        return false;
    }
    
    QTextStream out(&file);
    out << toPlainText();
    file.close();
    
    document()->setModified(false);
    return true;
}

bool CodeEditor::saveAsFile()
{
    QString fileName = QFileDialog::getSaveFileName(this, "Save File", m_filePath);
    if (fileName.isEmpty()) {
        return false;
    }
    
    m_filePath = fileName;
    return saveFile();
}

void CodeEditor::setBackgroundMedia(const QString &mediaPath)
{
    clearBackgroundMedia();
    
    QFileInfo fileInfo(mediaPath);
    QString suffix = fileInfo.suffix().toLower();
    
    if (suffix == "jpg" || suffix == "jpeg" || suffix == "png" || suffix == "bmp" || suffix == "tiff") {
        // Handle static images - use QLabel approach for consistency
        m_backgroundImage = QPixmap(mediaPath);
        if (!m_backgroundImage.isNull()) {
            m_hasBackgroundMedia = true;
            m_backgroundMediaPath = mediaPath;
            
            // Get viewport dimensions
            QRect viewportRect = viewport()->rect();
            
            // Scale image to fit viewport while keeping aspect ratio
            QPixmap scaledImage = m_backgroundImage.scaled(
                viewportRect.size(),
                Qt::KeepAspectRatio,
                Qt::SmoothTransformation
            );
            
            // Configure the label for static images
            m_backgroundLabel->setPixmap(scaledImage);
            m_backgroundLabel->setScaledContents(false); // Don't stretch, use actual scaled size
            m_backgroundLabel->setAlignment(Qt::AlignCenter); // Center the image
            
            // Position the label to cover the viewport area (0,0 relative to viewport)
            m_backgroundLabel->setParent(viewport());
            m_backgroundLabel->setGeometry(0, 0, viewportRect.width(), viewportRect.height());
            m_backgroundLabel->show();
            m_backgroundLabel->lower();
            
            // Apply transparency effect
            QGraphicsOpacityEffect *effect = new QGraphicsOpacityEffect(m_backgroundLabel);
            effect->setOpacity(0.3);
            m_backgroundLabel->setGraphicsEffect(effect);
        }
    } else if (suffix == "gif" || suffix == "webp") {
        // Handle animated images/videos - use QLabel with QMovie
        m_backgroundMovie = new QMovie(mediaPath, QByteArray(), this);
        
        if (m_backgroundMovie->isValid()) {
            m_hasBackgroundMedia = true;
            m_backgroundMediaPath = mediaPath;
            
            // Get viewport dimensions for initial scaling
            QRect viewportRect = viewport()->rect();
            QSize originalSize = m_backgroundMovie->currentPixmap().size();
            if (!originalSize.isEmpty()) {
                QSize scaledSize = originalSize.scaled(viewportRect.size(), Qt::KeepAspectRatio);
                m_backgroundMovie->setScaledSize(scaledSize);
            }
            
            // Configure the label for video display
            m_backgroundLabel->setMovie(m_backgroundMovie);
            m_backgroundLabel->setScaledContents(false); // Don't stretch
            m_backgroundLabel->setAlignment(Qt::AlignCenter); // Center the video
            
            // Position the label to cover the viewport area (0,0 relative to viewport)
            m_backgroundLabel->setParent(viewport());
            m_backgroundLabel->setGeometry(0, 0, viewportRect.width(), viewportRect.height());
            m_backgroundLabel->show();
            m_backgroundLabel->lower();
            
            // Apply transparency effect for the video
            QGraphicsOpacityEffect *effect = new QGraphicsOpacityEffect(m_backgroundLabel);
            effect->setOpacity(0.3);
            m_backgroundLabel->setGraphicsEffect(effect);
            
            // Connect signals for looping
            connect(m_backgroundMovie, &QMovie::finished, [this]() {
                if (m_backgroundMovie && m_backgroundMovie->state() != QMovie::Running) {
                    m_backgroundMovie->start();
                }
            });
            
            // Connect frame changed signal for immediate updates
            connect(m_backgroundMovie, &QMovie::frameChanged, [this](int) {
                if (m_backgroundLabel) {
                    m_backgroundLabel->update();
                }
            });
            
            // Start the movie
            m_backgroundMovie->start();
            
        } else {
            delete m_backgroundMovie;
            m_backgroundMovie = nullptr;
        }
    }
}

void CodeEditor::clearBackgroundMedia()
{
    m_hasBackgroundMedia = false;
    m_backgroundMediaPath.clear();
    m_backgroundImage = QPixmap();
    
    if (m_backgroundMovie) {
        m_backgroundMovie->stop();
        m_backgroundMovie->disconnect(); // Disconnect all signals
        delete m_backgroundMovie;
        m_backgroundMovie = nullptr;
    }
    
    // Clear the label and remove any graphics effects
    if (m_backgroundLabel) {
        m_backgroundLabel->clear();
        m_backgroundLabel->setGraphicsEffect(nullptr);
        m_backgroundLabel->hide();
        // Reset parent to viewport if it was changed
        m_backgroundLabel->setParent(viewport());
    }
    
    // Force refresh to clear the background
    viewport()->update();
    update();
}

void CodeEditor::updateBackgroundGeometry()
{
    if (m_backgroundLabel && m_hasBackgroundMedia) {
        // Get the viewport rect - this is the visible area of the editor
        QRect viewportRect = viewport()->rect();
        
        // Position the label to cover the entire viewport area
        // The label should stay fixed relative to the viewport, not the content
        m_backgroundLabel->setGeometry(0, 0, viewportRect.width(), viewportRect.height());
        
        if (m_backgroundMovie && m_backgroundMovie->isValid()) {
            // For videos/GIFs - scale to match viewport height while keeping aspect ratio
            QSize originalSize = m_backgroundMovie->currentPixmap().size();
            if (!originalSize.isEmpty()) {
                // Calculate scaled size maintaining aspect ratio
                QSize scaledSize = originalSize.scaled(viewportRect.size(), Qt::KeepAspectRatio);
                m_backgroundMovie->setScaledSize(scaledSize);
            }
        } else if (!m_backgroundImage.isNull()) {
            // For static images - scale to match viewport size while keeping aspect ratio
            QPixmap scaledImage = m_backgroundImage.scaled(
                viewportRect.size(),
                Qt::KeepAspectRatio,
                Qt::SmoothTransformation
            );
            m_backgroundLabel->setPixmap(scaledImage);
        }
        
        // Ensure the background stays behind the text
        m_backgroundLabel->lower();
        
        // Make sure it's visible if we have background media
        if (!m_backgroundLabel->isVisible()) {
            m_backgroundLabel->show();
        }
    }
}

void CodeEditor::resizeEvent(QResizeEvent *event)
{
    QPlainTextEdit::resizeEvent(event);
    
    QRect cr = contentsRect();
    m_lineNumberArea->setGeometry(QRect(cr.left(), cr.top(), lineNumberAreaWidth(), cr.height()));
    
    updateBackgroundGeometry();
}

void CodeEditor::paintEvent(QPaintEvent *event)
{
    // Draw the text editor content
    // Background media is now handled entirely by the QLabel which stays fixed to viewport
    QPlainTextEdit::paintEvent(event);
}

void CodeEditor::keyPressEvent(QKeyEvent *event)
{
    // Handle auto-indentation
    if (event->key() == Qt::Key_Return || event->key() == Qt::Key_Enter) {
        QString currentLine = textCursor().block().text();
        QString indent;
        for (int i = 0; i < currentLine.length() && currentLine[i].isSpace(); ++i) {
            indent += currentLine[i];
        }
        
        QPlainTextEdit::keyPressEvent(event);
        insertPlainText(indent);
        return;
    }
    
    QPlainTextEdit::keyPressEvent(event);
}

void CodeEditor::updateLineNumberAreaWidth(int /* newBlockCount */)
{
    setViewportMargins(lineNumberAreaWidth(), 0, 0, 0);
}

void CodeEditor::updateLineNumberArea(const QRect &rect, int dy)
{
    if (dy)
        m_lineNumberArea->scroll(0, dy);
    else
        m_lineNumberArea->update(0, rect.y(), m_lineNumberArea->width(), rect.height());

    if (rect.contains(viewport()->rect()))
        updateLineNumberAreaWidth(0);
}

void CodeEditor::highlightCurrentLine()
{
    QList<QTextEdit::ExtraSelection> extraSelections;

    if (!isReadOnly()) {
        QTextEdit::ExtraSelection selection;

        QColor lineColor = QColor(Qt::yellow).lighter(160);
        lineColor.setAlpha(50);

        selection.format.setBackground(lineColor);
        selection.format.setProperty(QTextFormat::FullWidthSelection, true);
        selection.cursor = textCursor();
        selection.cursor.clearSelection();
        extraSelections.append(selection);
    }

    setExtraSelections(extraSelections);
}

int CodeEditor::lineNumberAreaWidth()
{
    int digits = 1;
    int max = qMax(1, blockCount());
    while (max >= 10) {
        max /= 10;
        ++digits;
    }

    int space = 3 + fontMetrics().horizontalAdvance(QLatin1Char('9')) * digits;
    return space;
}

void CodeEditor::lineNumberAreaPaintEvent(QPaintEvent *event)
{
    QPainter painter(m_lineNumberArea);
    painter.fillRect(event->rect(), QColor(60, 60, 60));

    QTextBlock block = firstVisibleBlock();
    int blockNumber = block.blockNumber();
    int top = (int) blockBoundingGeometry(block).translated(contentOffset()).top();
    int bottom = top + (int) blockBoundingRect(block).height();

    painter.setPen(QColor(150, 150, 150));
    
    while (block.isValid() && top <= event->rect().bottom()) {
        if (block.isVisible() && bottom >= event->rect().top()) {
            QString number = QString::number(blockNumber + 1);
            painter.drawText(0, top, m_lineNumberArea->width() - 3, fontMetrics().height(),
                           Qt::AlignRight, number);
        }

        block = block.next();
        top = bottom;
        bottom = top + (int) blockBoundingRect(block).height();
        ++blockNumber;
    }
}

void CodeEditor::selectBackgroundMedia()
{
    QString filter = "Media Files (*.jpg *.jpeg *.png *.bmp *.tiff *.gif *.webp *.mp4 *.avi *.mov);;";
    filter += "Images (*.jpg *.jpeg *.png *.bmp *.tiff);;";
    filter += "Videos (*.gif *.webp *.mp4 *.avi *.mov);;";
    filter += "All Files (*)";
    
    QString mediaPath = QFileDialog::getOpenFileName(this, "Select Background Media", "", filter);
    if (!mediaPath.isEmpty()) {
        setBackgroundMedia(mediaPath);
    }
}

void CodeEditor::clearBackground()
{
    clearBackgroundMedia();
}
