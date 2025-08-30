#ifndef THEMECUSTOMIZATIONDIALOG_H
#define THEMECUSTOMIZATIONDIALOG_H

#include <QDialog>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QGridLayout>
#include <QLabel>
#include <QPushButton>
#include <QColorDialog>
#include <QGroupBox>
#include <QScrollArea>
#include <QPalette>
#include <QColor>
#include <QFrame>

class ThemeCustomizationDialog : public QDialog
{
    Q_OBJECT

public:
    explicit ThemeCustomizationDialog(QWidget *parent = nullptr);

private slots:
    void selectColor();
    void resetToDefaults();
    void applyCustomTheme();
    void previewChanges();

private:
    void setupUI();
    void createColorControls();
    void updateColorPreview(QPushButton* colorButton, const QColor& color);
    void loadCurrentColors();
    void applyColors();
    
    // UI Elements
    QVBoxLayout *m_mainLayout;
    QScrollArea *m_scrollArea;
    QWidget *m_scrollContent;
    QGridLayout *m_colorGrid;
    
    // Color control groups
    QGroupBox *m_windowColorsGroup;
    QGroupBox *m_textColorsGroup;
    QGroupBox *m_buttonColorsGroup;
    QGroupBox *m_highlightColorsGroup;
    QGroupBox *m_editorColorsGroup;
    
    // Action buttons
    QPushButton *m_resetButton;
    QPushButton *m_applyButton;
    QPushButton *m_previewButton;
    QPushButton *m_cancelButton;
    QPushButton *m_okButton;
    
    // Color buttons and their corresponding colors
    struct ColorControl {
        QPushButton* button;
        QColor color;
        QPalette::ColorRole role;
        QPalette::ColorGroup group;
        QString description;
    };
    
    QList<ColorControl> m_colorControls;
    
    // Current theme colors
    QColor m_windowColor;
    QColor m_windowTextColor;
    QColor m_baseColor;
    QColor m_alternateBaseColor;
    QColor m_textColor;
    QColor m_brightTextColor;
    QColor m_buttonColor;
    QColor m_buttonTextColor;
    QColor m_highlightColor;
    QColor m_highlightedTextColor;
    QColor m_disabledTextColor;
    
    // Editor specific colors
    QColor m_editorBackgroundColor;
    QColor m_lineNumberAreaColor;
    QColor m_lineNumberTextColor;
    QColor m_currentLineColor;
    QColor m_selectionColor;
    
    // Original colors for reset
    QPalette m_originalPalette;
};

#endif // THEMECUSTOMIZATIONDIALOG_H
