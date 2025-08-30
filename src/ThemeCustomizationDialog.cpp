#include "ThemeCustomizationDialog.h"
#include "ThemeManager.h"
#include <QApplication>
#include <QColorDialog>
#include <QMessageBox>
#include <QSizePolicy>

ThemeCustomizationDialog::ThemeCustomizationDialog(QWidget *parent)
    : QDialog(parent)
    , m_mainLayout(nullptr)
    , m_scrollArea(nullptr)
    , m_scrollContent(nullptr)
    , m_colorGrid(nullptr)
{
    setWindowTitle("Customize Theme Colors");
    setMinimumSize(600, 700);
    resize(650, 750);
    
    // Store original palette for reset functionality
    m_originalPalette = QApplication::palette();
    
    setupUI();
    loadCurrentColors();
}

void ThemeCustomizationDialog::setupUI()
{
    m_mainLayout = new QVBoxLayout(this);
    
    // Create scroll area for color controls
    m_scrollArea = new QScrollArea(this);
    m_scrollContent = new QWidget();
    m_scrollArea->setWidget(m_scrollContent);
    m_scrollArea->setWidgetResizable(true);
    m_scrollArea->setHorizontalScrollBarPolicy(Qt::ScrollBarAsNeeded);
    m_scrollArea->setVerticalScrollBarPolicy(Qt::ScrollBarAsNeeded);
    
    QVBoxLayout *scrollLayout = new QVBoxLayout(m_scrollContent);
    
    // Create color control groups
    createColorControls();
    
    // Add groups to scroll layout
    scrollLayout->addWidget(m_windowColorsGroup);
    scrollLayout->addWidget(m_textColorsGroup);
    scrollLayout->addWidget(m_buttonColorsGroup);
    scrollLayout->addWidget(m_highlightColorsGroup);
    scrollLayout->addWidget(m_editorColorsGroup);
    scrollLayout->addStretch();
    
    m_mainLayout->addWidget(m_scrollArea);
    
    // Create action buttons
    QHBoxLayout *buttonLayout = new QHBoxLayout();
    
    m_previewButton = new QPushButton("Preview", this);
    m_resetButton = new QPushButton("Reset to Default", this);
    m_cancelButton = new QPushButton("Cancel", this);
    m_okButton = new QPushButton("OK", this);
    
    m_previewButton->setToolTip("Preview changes without applying them permanently");
    m_resetButton->setToolTip("Reset all colors to the current theme defaults");
    
    buttonLayout->addWidget(m_previewButton);
    buttonLayout->addWidget(m_resetButton);
    buttonLayout->addStretch();
    buttonLayout->addWidget(m_cancelButton);
    buttonLayout->addWidget(m_okButton);
    
    m_mainLayout->addLayout(buttonLayout);
    
    // Connect signals
    connect(m_previewButton, &QPushButton::clicked, this, &ThemeCustomizationDialog::previewChanges);
    connect(m_resetButton, &QPushButton::clicked, this, &ThemeCustomizationDialog::resetToDefaults);
    connect(m_cancelButton, &QPushButton::clicked, this, &QDialog::reject);
    connect(m_okButton, &QPushButton::clicked, this, &ThemeCustomizationDialog::applyCustomTheme);
}

void ThemeCustomizationDialog::createColorControls()
{
    // Window Colors Group
    m_windowColorsGroup = new QGroupBox("Window Colors", this);
    QGridLayout *windowLayout = new QGridLayout(m_windowColorsGroup);
    
    int row = 0;
    
    // Window background
    QPushButton *windowBtn = new QPushButton(this);
    windowBtn->setMinimumSize(50, 30);
    windowLayout->addWidget(new QLabel("Window Background:"), row, 0);
    windowLayout->addWidget(windowBtn, row, 1);
    connect(windowBtn, &QPushButton::clicked, this, &ThemeCustomizationDialog::selectColor);
    m_colorControls.append({windowBtn, QColor(), QPalette::Window, QPalette::Active, "Window Background"});
    row++;
    
    // Window text
    QPushButton *windowTextBtn = new QPushButton(this);
    windowTextBtn->setMinimumSize(50, 30);
    windowLayout->addWidget(new QLabel("Window Text:"), row, 0);
    windowLayout->addWidget(windowTextBtn, row, 1);
    connect(windowTextBtn, &QPushButton::clicked, this, &ThemeCustomizationDialog::selectColor);
    m_colorControls.append({windowTextBtn, QColor(), QPalette::WindowText, QPalette::Active, "Window Text"});
    row++;
    
    // Base (input backgrounds)
    QPushButton *baseBtn = new QPushButton(this);
    baseBtn->setMinimumSize(50, 30);
    windowLayout->addWidget(new QLabel("Input Background:"), row, 0);
    windowLayout->addWidget(baseBtn, row, 1);
    connect(baseBtn, &QPushButton::clicked, this, &ThemeCustomizationDialog::selectColor);
    m_colorControls.append({baseBtn, QColor(), QPalette::Base, QPalette::Active, "Input Background"});
    row++;
    
    // Alternate base
    QPushButton *altBaseBtn = new QPushButton(this);
    altBaseBtn->setMinimumSize(50, 30);
    windowLayout->addWidget(new QLabel("Alternate Background:"), row, 0);
    windowLayout->addWidget(altBaseBtn, row, 1);
    connect(altBaseBtn, &QPushButton::clicked, this, &ThemeCustomizationDialog::selectColor);
    m_colorControls.append({altBaseBtn, QColor(), QPalette::AlternateBase, QPalette::Active, "Alternate Background"});
    
    // Text Colors Group
    m_textColorsGroup = new QGroupBox("Text Colors", this);
    QGridLayout *textLayout = new QGridLayout(m_textColorsGroup);
    
    row = 0;
    
    // Text color
    QPushButton *textBtn = new QPushButton(this);
    textBtn->setMinimumSize(50, 30);
    textLayout->addWidget(new QLabel("Text Color:"), row, 0);
    textLayout->addWidget(textBtn, row, 1);
    connect(textBtn, &QPushButton::clicked, this, &ThemeCustomizationDialog::selectColor);
    m_colorControls.append({textBtn, QColor(), QPalette::Text, QPalette::Active, "Text Color"});
    row++;
    
    // Bright text
    QPushButton *brightTextBtn = new QPushButton(this);
    brightTextBtn->setMinimumSize(50, 30);
    textLayout->addWidget(new QLabel("Bright Text:"), row, 0);
    textLayout->addWidget(brightTextBtn, row, 1);
    connect(brightTextBtn, &QPushButton::clicked, this, &ThemeCustomizationDialog::selectColor);
    m_colorControls.append({brightTextBtn, QColor(), QPalette::BrightText, QPalette::Active, "Bright Text"});
    row++;
    
    // Disabled text
    QPushButton *disabledTextBtn = new QPushButton(this);
    disabledTextBtn->setMinimumSize(50, 30);
    textLayout->addWidget(new QLabel("Disabled Text:"), row, 0);
    textLayout->addWidget(disabledTextBtn, row, 1);
    connect(disabledTextBtn, &QPushButton::clicked, this, &ThemeCustomizationDialog::selectColor);
    m_colorControls.append({disabledTextBtn, QColor(), QPalette::Text, QPalette::Disabled, "Disabled Text"});
    
    // Button Colors Group
    m_buttonColorsGroup = new QGroupBox("Button Colors", this);
    QGridLayout *buttonLayout = new QGridLayout(m_buttonColorsGroup);
    
    row = 0;
    
    // Button background
    QPushButton *buttonBtn = new QPushButton(this);
    buttonBtn->setMinimumSize(50, 30);
    buttonLayout->addWidget(new QLabel("Button Background:"), row, 0);
    buttonLayout->addWidget(buttonBtn, row, 1);
    connect(buttonBtn, &QPushButton::clicked, this, &ThemeCustomizationDialog::selectColor);
    m_colorControls.append({buttonBtn, QColor(), QPalette::Button, QPalette::Active, "Button Background"});
    row++;
    
    // Button text
    QPushButton *buttonTextBtn = new QPushButton(this);
    buttonTextBtn->setMinimumSize(50, 30);
    buttonLayout->addWidget(new QLabel("Button Text:"), row, 0);
    buttonLayout->addWidget(buttonTextBtn, row, 1);
    connect(buttonTextBtn, &QPushButton::clicked, this, &ThemeCustomizationDialog::selectColor);
    m_colorControls.append({buttonTextBtn, QColor(), QPalette::ButtonText, QPalette::Active, "Button Text"});
    
    // Highlight Colors Group
    m_highlightColorsGroup = new QGroupBox("Highlight Colors", this);
    QGridLayout *highlightLayout = new QGridLayout(m_highlightColorsGroup);
    
    row = 0;
    
    // Highlight background
    QPushButton *highlightBtn = new QPushButton(this);
    highlightBtn->setMinimumSize(50, 30);
    highlightLayout->addWidget(new QLabel("Highlight Background:"), row, 0);
    highlightLayout->addWidget(highlightBtn, row, 1);
    connect(highlightBtn, &QPushButton::clicked, this, &ThemeCustomizationDialog::selectColor);
    m_colorControls.append({highlightBtn, QColor(), QPalette::Highlight, QPalette::Active, "Highlight Background"});
    row++;
    
    // Highlighted text
    QPushButton *highlightTextBtn = new QPushButton(this);
    highlightTextBtn->setMinimumSize(50, 30);
    highlightLayout->addWidget(new QLabel("Highlighted Text:"), row, 0);
    highlightLayout->addWidget(highlightTextBtn, row, 1);
    connect(highlightTextBtn, &QPushButton::clicked, this, &ThemeCustomizationDialog::selectColor);
    m_colorControls.append({highlightTextBtn, QColor(), QPalette::HighlightedText, QPalette::Active, "Highlighted Text"});
    
    // Editor Colors Group
    m_editorColorsGroup = new QGroupBox("Editor Specific Colors", this);
    QGridLayout *editorLayout = new QGridLayout(m_editorColorsGroup);
    
    row = 0;
    
    // Line number area
    QPushButton *lineNumAreaBtn = new QPushButton(this);
    lineNumAreaBtn->setMinimumSize(50, 30);
    editorLayout->addWidget(new QLabel("Line Number Area:"), row, 0);
    editorLayout->addWidget(lineNumAreaBtn, row, 1);
    connect(lineNumAreaBtn, &QPushButton::clicked, this, &ThemeCustomizationDialog::selectColor);
    // Note: Editor colors will be handled separately as they're not standard palette colors
    row++;
    
    // Line number text
    QPushButton *lineNumTextBtn = new QPushButton(this);
    lineNumTextBtn->setMinimumSize(50, 30);
    editorLayout->addWidget(new QLabel("Line Number Text:"), row, 0);
    editorLayout->addWidget(lineNumTextBtn, row, 1);
    connect(lineNumTextBtn, &QPushButton::clicked, this, &ThemeCustomizationDialog::selectColor);
    row++;
    
    // Current line highlight
    QPushButton *currentLineBtn = new QPushButton(this);
    currentLineBtn->setMinimumSize(50, 30);
    editorLayout->addWidget(new QLabel("Current Line:"), row, 0);
    editorLayout->addWidget(currentLineBtn, row, 1);
    connect(currentLineBtn, &QPushButton::clicked, this, &ThemeCustomizationDialog::selectColor);
}

void ThemeCustomizationDialog::selectColor()
{
    QPushButton *senderButton = qobject_cast<QPushButton*>(sender());
    if (!senderButton) return;
    
    // Find the color control for this button
    ColorControl *control = nullptr;
    for (auto &colorControl : m_colorControls) {
        if (colorControl.button == senderButton) {
            control = &colorControl;
            break;
        }
    }
    
    if (!control) {
        // Handle editor-specific colors
        QColor currentColor = senderButton->palette().color(QPalette::Button);
        QColor newColor = QColorDialog::getColor(currentColor, this, "Select Color");
        if (newColor.isValid()) {
            updateColorPreview(senderButton, newColor);
        }
        return;
    }
    
    QColor currentColor = control->color.isValid() ? control->color : 
                         QApplication::palette().color(control->group, control->role);
    
    QColor newColor = QColorDialog::getColor(currentColor, this, 
                                           QString("Select %1 Color").arg(control->description));
    
    if (newColor.isValid()) {
        control->color = newColor;
        updateColorPreview(senderButton, newColor);
    }
}

void ThemeCustomizationDialog::updateColorPreview(QPushButton* colorButton, const QColor& color)
{
    QString buttonStyle = QString(
        "QPushButton {"
        "    background-color: %1;"
        "    border: 2px solid #555555;"
        "    border-radius: 4px;"
        "    color: %2;"
        "}"
        "QPushButton:hover {"
        "    border: 2px solid #777777;"
        "}"
    ).arg(color.name())
     .arg(color.lightness() > 128 ? "#000000" : "#ffffff");
    
    colorButton->setStyleSheet(buttonStyle);
    colorButton->setText(color.name());
}

void ThemeCustomizationDialog::loadCurrentColors()
{
    QPalette currentPalette = QApplication::palette();
    
    // Load current colors into controls
    for (auto &control : m_colorControls) {
        control.color = currentPalette.color(control.group, control.role);
        updateColorPreview(control.button, control.color);
    }
    
    // Load editor-specific colors (these would need to be retrieved from CodeEditor)
    // For now, use some defaults
    m_lineNumberAreaColor = QColor(60, 60, 60);
    m_lineNumberTextColor = QColor(150, 150, 150);
    m_currentLineColor = QColor(Qt::yellow).lighter(160);
    m_currentLineColor.setAlpha(50);
    
    // Update editor color previews if we have the buttons
    // This would be done after we identify which buttons correspond to editor colors
}

void ThemeCustomizationDialog::resetToDefaults()
{
    // Reset to the current theme (not custom)
    ThemeManager::Theme currentTheme = ThemeManager::instance()->currentTheme();
    if (currentTheme != ThemeManager::CustomTheme) {
        ThemeManager::applyTheme(currentTheme);
    } else {
        // If we're already on custom theme, reset to dark theme
        ThemeManager::applyDarkTheme();
    }
    
    // Reload the colors from the current theme
    loadCurrentColors();
    
    QMessageBox::information(this, "Reset Complete", 
                           "Colors have been reset to the current theme defaults.");
}

void ThemeCustomizationDialog::previewChanges()
{
    applyColors();
    QMessageBox::information(this, "Preview Applied", 
                           "Preview has been applied. Click OK to keep changes or Cancel to revert.");
}

void ThemeCustomizationDialog::applyCustomTheme()
{
    applyColors();
    accept();
}

void ThemeCustomizationDialog::applyColors()
{
    // Create custom colors structure
    ThemeManager::CustomColors customColors;
    
    // Extract colors from our controls
    for (const auto &control : m_colorControls) {
        if (!control.color.isValid()) continue;
        
        switch (control.role) {
            case QPalette::Window:
                customColors.windowColor = control.color;
                break;
            case QPalette::WindowText:
                customColors.windowTextColor = control.color;
                break;
            case QPalette::Base:
                customColors.baseColor = control.color;
                break;
            case QPalette::AlternateBase:
                customColors.alternateBaseColor = control.color;
                break;
            case QPalette::Text:
                if (control.group == QPalette::Active) {
                    customColors.textColor = control.color;
                } else if (control.group == QPalette::Disabled) {
                    customColors.disabledTextColor = control.color;
                }
                break;
            case QPalette::BrightText:
                customColors.brightTextColor = control.color;
                break;
            case QPalette::Button:
                customColors.buttonColor = control.color;
                break;
            case QPalette::ButtonText:
                customColors.buttonTextColor = control.color;
                break;
            case QPalette::Highlight:
                customColors.highlightColor = control.color;
                break;
            case QPalette::HighlightedText:
                customColors.highlightedTextColor = control.color;
                break;
            default:
                break;
        }
    }
    
    // Apply the custom theme using ThemeManager
    ThemeManager::applyCustomTheme(customColors);
}
