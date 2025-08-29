#include "SyntaxHighlighter.h"

SyntaxHighlighter::SyntaxHighlighter(QTextDocument *parent)
    : QSyntaxHighlighter(parent)
{
    // Initialize formats with dark theme colors
    m_keywordFormat.setForeground(QColor(86, 156, 214)); // Light blue
    m_keywordFormat.setFontWeight(QFont::Bold);

    m_classFormat.setForeground(QColor(78, 201, 176)); // Teal
    m_classFormat.setFontWeight(QFont::Bold);

    m_singleLineCommentFormat.setForeground(QColor(106, 153, 85)); // Green
    m_singleLineCommentFormat.setFontItalic(true);

    m_multiLineCommentFormat.setForeground(QColor(106, 153, 85)); // Green
    m_multiLineCommentFormat.setFontItalic(true);

    m_quotationFormat.setForeground(QColor(206, 145, 120)); // Orange-ish

    m_functionFormat.setForeground(QColor(220, 220, 170)); // Light yellow
    m_functionFormat.setFontWeight(QFont::Bold);

    m_numberFormat.setForeground(QColor(181, 206, 168)); // Light green

    m_preprocessorFormat.setForeground(QColor(155, 155, 155)); // Gray
    m_preprocessorFormat.setFontWeight(QFont::Bold);
    
    // Setup generic highlighting by default
    setupGenericHighlighting();
}

void SyntaxHighlighter::setFileExtension(const QString &extension)
{
    if (m_currentExtension == extension) {
        return;
    }
    
    m_currentExtension = extension.toLower();
    m_highlightingRules.clear();
    
    if (extension == "cpp" || extension == "cc" || extension == "cxx" || 
        extension == "c" || extension == "h" || extension == "hpp") {
        setupCppHighlighting();
    } else if (extension == "py") {
        setupPythonHighlighting();
    } else if (extension == "js" || extension == "ts" || extension == "jsx" || extension == "tsx") {
        setupJavaScriptHighlighting();
    } else if (extension == "json") {
        setupJsonHighlighting();
    } else if (extension == "xml" || extension == "html" || extension == "htm") {
        setupXmlHighlighting();
    } else {
        setupGenericHighlighting();
    }
    
    rehighlight();
}

void SyntaxHighlighter::setupCppHighlighting()
{
    HighlightingRule rule;

    // C++ keywords
    QStringList keywordPatterns;
    keywordPatterns << "\\bauto\\b" << "\\bbool\\b" << "\\bbreak\\b" << "\\bcase\\b"
                    << "\\bcatch\\b" << "\\bchar\\b" << "\\bclass\\b" << "\\bconst\\b"
                    << "\\bconstexpr\\b" << "\\bcontinue\\b" << "\\bdefault\\b" << "\\bdelete\\b"
                    << "\\bdo\\b" << "\\bdouble\\b" << "\\belse\\b" << "\\benum\\b"
                    << "\\bexplicit\\b" << "\\bextern\\b" << "\\bfalse\\b" << "\\bfloat\\b"
                    << "\\bfor\\b" << "\\bfriend\\b" << "\\bgoto\\b" << "\\bif\\b"
                    << "\\binline\\b" << "\\bint\\b" << "\\blong\\b" << "\\bmutable\\b"
                    << "\\bnamespace\\b" << "\\bnew\\b" << "\\bnoexcept\\b" << "\\bnullptr\\b"
                    << "\\boperator\\b" << "\\bprivate\\b" << "\\bprotected\\b" << "\\bpublic\\b"
                    << "\\breturn\\b" << "\\bshort\\b" << "\\bsigned\\b" << "\\bsizeof\\b"
                    << "\\bstatic\\b" << "\\bstruct\\b" << "\\bswitch\\b" << "\\btemplate\\b"
                    << "\\bthis\\b" << "\\bthrow\\b" << "\\btrue\\b" << "\\btry\\b"
                    << "\\btypedef\\b" << "\\btypeid\\b" << "\\btypename\\b" << "\\bunion\\b"
                    << "\\bunsigned\\b" << "\\busing\\b" << "\\bvirtual\\b" << "\\bvoid\\b"
                    << "\\bvolatile\\b" << "\\bwhile\\b";

    foreach (const QString &pattern, keywordPatterns) {
        rule.pattern = QRegularExpression(pattern);
        rule.format = m_keywordFormat;
        m_highlightingRules.append(rule);
    }

    // Class names
    rule.pattern = QRegularExpression("\\b[A-Z][a-zA-Z0-9_]*\\b");
    rule.format = m_classFormat;
    m_highlightingRules.append(rule);

    // Single line comment
    rule.pattern = QRegularExpression("//[^\n]*");
    rule.format = m_singleLineCommentFormat;
    m_highlightingRules.append(rule);

    // Multi-line comment
    m_commentStartExpression = QRegularExpression("/\\*");
    m_commentEndExpression = QRegularExpression("\\*/");

    // Quotation
    rule.pattern = QRegularExpression("\".*\"");
    rule.format = m_quotationFormat;
    m_highlightingRules.append(rule);

    // Functions
    rule.pattern = QRegularExpression("\\b[A-Za-z_][A-Za-z0-9_]*(?=\\s*\\()");
    rule.format = m_functionFormat;
    m_highlightingRules.append(rule);

    // Numbers
    rule.pattern = QRegularExpression("\\b\\d+(\\.\\d+)?([eE][+-]?\\d+)?[fFlL]?\\b");
    rule.format = m_numberFormat;
    m_highlightingRules.append(rule);

    // Preprocessor
    rule.pattern = QRegularExpression("#[a-zA-Z_][a-zA-Z0-9_]*");
    rule.format = m_preprocessorFormat;
    m_highlightingRules.append(rule);
}

void SyntaxHighlighter::setupPythonHighlighting()
{
    HighlightingRule rule;

    // Python keywords
    QStringList keywordPatterns;
    keywordPatterns << "\\band\\b" << "\\bas\\b" << "\\bassert\\b" << "\\bbreak\\b"
                    << "\\bclass\\b" << "\\bcontinue\\b" << "\\bdef\\b" << "\\bdel\\b"
                    << "\\belif\\b" << "\\belse\\b" << "\\bexcept\\b" << "\\bexec\\b"
                    << "\\bfinally\\b" << "\\bfor\\b" << "\\bfrom\\b" << "\\bglobal\\b"
                    << "\\bif\\b" << "\\bimport\\b" << "\\bin\\b" << "\\bis\\b"
                    << "\\blambda\\b" << "\\bnot\\b" << "\\bor\\b" << "\\bpass\\b"
                    << "\\bprint\\b" << "\\braise\\b" << "\\breturn\\b" << "\\btry\\b"
                    << "\\bwhile\\b" << "\\bwith\\b" << "\\byield\\b" << "\\bTrue\\b"
                    << "\\bFalse\\b" << "\\bNone\\b";

    foreach (const QString &pattern, keywordPatterns) {
        rule.pattern = QRegularExpression(pattern);
        rule.format = m_keywordFormat;
        m_highlightingRules.append(rule);
    }

    // Single line comment
    rule.pattern = QRegularExpression("#[^\n]*");
    rule.format = m_singleLineCommentFormat;
    m_highlightingRules.append(rule);

    // String literals
    rule.pattern = QRegularExpression("\".*\"|'.*'");
    rule.format = m_quotationFormat;
    m_highlightingRules.append(rule);

    // Functions
    rule.pattern = QRegularExpression("\\bdef\\s+([A-Za-z_][A-Za-z0-9_]*)");
    rule.format = m_functionFormat;
    m_highlightingRules.append(rule);

    // Numbers
    rule.pattern = QRegularExpression("\\b\\d+(\\.\\d+)?([eE][+-]?\\d+)?\\b");
    rule.format = m_numberFormat;
    m_highlightingRules.append(rule);
}

void SyntaxHighlighter::setupJavaScriptHighlighting()
{
    HighlightingRule rule;

    // JavaScript keywords
    QStringList keywordPatterns;
    keywordPatterns << "\\bbreak\\b" << "\\bcase\\b" << "\\bcatch\\b" << "\\bconst\\b"
                    << "\\bcontinue\\b" << "\\bdefault\\b" << "\\bdelete\\b" << "\\bdo\\b"
                    << "\\belse\\b" << "\\bfalse\\b" << "\\bfinally\\b" << "\\bfor\\b"
                    << "\\bfunction\\b" << "\\bif\\b" << "\\bin\\b" << "\\binstanceof\\b"
                    << "\\blet\\b" << "\\bnew\\b" << "\\bnull\\b" << "\\breturn\\b"
                    << "\\bswitch\\b" << "\\bthis\\b" << "\\bthrow\\b" << "\\btrue\\b"
                    << "\\btry\\b" << "\\btypeof\\b" << "\\bundefined\\b" << "\\bvar\\b"
                    << "\\bvoid\\b" << "\\bwhile\\b" << "\\bwith\\b" << "\\byield\\b";

    foreach (const QString &pattern, keywordPatterns) {
        rule.pattern = QRegularExpression(pattern);
        rule.format = m_keywordFormat;
        m_highlightingRules.append(rule);
    }

    // Single line comment
    rule.pattern = QRegularExpression("//[^\n]*");
    rule.format = m_singleLineCommentFormat;
    m_highlightingRules.append(rule);

    // Multi-line comment
    m_commentStartExpression = QRegularExpression("/\\*");
    m_commentEndExpression = QRegularExpression("\\*/");

    // String literals
    rule.pattern = QRegularExpression("\".*\"|'.*'|`.*`");
    rule.format = m_quotationFormat;
    m_highlightingRules.append(rule);

    // Functions
    rule.pattern = QRegularExpression("\\bfunction\\s+([A-Za-z_][A-Za-z0-9_]*)");
    rule.format = m_functionFormat;
    m_highlightingRules.append(rule);

    // Numbers
    rule.pattern = QRegularExpression("\\b\\d+(\\.\\d+)?([eE][+-]?\\d+)?\\b");
    rule.format = m_numberFormat;
    m_highlightingRules.append(rule);
}

void SyntaxHighlighter::setupJsonHighlighting()
{
    HighlightingRule rule;

    // JSON strings (keys and values)
    rule.pattern = QRegularExpression("\"[^\"]*\"");
    rule.format = m_quotationFormat;
    m_highlightingRules.append(rule);

    // JSON numbers
    rule.pattern = QRegularExpression("\\b\\d+(\\.\\d+)?([eE][+-]?\\d+)?\\b");
    rule.format = m_numberFormat;
    m_highlightingRules.append(rule);

    // JSON keywords
    QStringList keywordPatterns;
    keywordPatterns << "\\btrue\\b" << "\\bfalse\\b" << "\\bnull\\b";

    foreach (const QString &pattern, keywordPatterns) {
        rule.pattern = QRegularExpression(pattern);
        rule.format = m_keywordFormat;
        m_highlightingRules.append(rule);
    }
}

void SyntaxHighlighter::setupXmlHighlighting()
{
    HighlightingRule rule;

    // XML keywords
    rule.pattern = QRegularExpression("<\\b[A-Za-z]+(?=\\s|>|/>)");
    rule.format = m_keywordFormat;
    m_highlightingRules.append(rule);

    rule.pattern = QRegularExpression("</\\b[A-Za-z]+>");
    rule.format = m_keywordFormat;
    m_highlightingRules.append(rule);

    // XML attributes
    rule.pattern = QRegularExpression("\\b[A-Za-z]+(?=\\s*=)");
    rule.format = m_classFormat;
    m_highlightingRules.append(rule);

    // XML values
    rule.pattern = QRegularExpression("\"[^\"]*\"");
    rule.format = m_quotationFormat;
    m_highlightingRules.append(rule);

    // XML comments
    rule.pattern = QRegularExpression("<!--[^>]*-->");
    rule.format = m_singleLineCommentFormat;
    m_highlightingRules.append(rule);
}

void SyntaxHighlighter::setupGenericHighlighting()
{
    HighlightingRule rule;

    // Generic string literals
    rule.pattern = QRegularExpression("\".*\"|'.*'");
    rule.format = m_quotationFormat;
    m_highlightingRules.append(rule);

    // Generic numbers
    rule.pattern = QRegularExpression("\\b\\d+(\\.\\d+)?\\b");
    rule.format = m_numberFormat;
    m_highlightingRules.append(rule);

    // Generic single line comments
    rule.pattern = QRegularExpression("(//|#)[^\n]*");
    rule.format = m_singleLineCommentFormat;
    m_highlightingRules.append(rule);
}

void SyntaxHighlighter::highlightBlock(const QString &text)
{
    foreach (const HighlightingRule &rule, m_highlightingRules) {
        QRegularExpressionMatchIterator matchIterator = rule.pattern.globalMatch(text);
        while (matchIterator.hasNext()) {
            QRegularExpressionMatch match = matchIterator.next();
            setFormat(match.capturedStart(), match.capturedLength(), rule.format);
        }
    }

    // Handle multi-line comments for languages that support them
    if (!m_commentStartExpression.pattern().isEmpty()) {
        setCurrentBlockState(0);

        QRegularExpressionMatch startMatch;
        int startIndex = 0;
        if (previousBlockState() != 1)
            startIndex = text.indexOf(m_commentStartExpression, 0, &startMatch);

        while (startIndex >= 0) {
            QRegularExpressionMatch endMatch;
            int endIndex = text.indexOf(m_commentEndExpression, startIndex, &endMatch);
            int commentLength = 0;
            if (endIndex == -1) {
                setCurrentBlockState(1);
                commentLength = text.length() - startIndex;
            } else {
                commentLength = endIndex - startIndex + endMatch.capturedLength();
            }
            setFormat(startIndex, commentLength, m_multiLineCommentFormat);
            startIndex = text.indexOf(m_commentStartExpression, startIndex + commentLength, &startMatch);
        }
    }
}
