#include "ThemeManager.h"

ThemeManager* ThemeManager::s_instance = nullptr;

ThemeManager* ThemeManager::instance()
{
    if (!s_instance) {
        s_instance = new ThemeManager();
    }
    return s_instance;
}

ThemeManager::ThemeManager(QObject *parent)
    : QObject(parent)
    , m_currentTheme(DarkTheme)
{
}

void ThemeManager::applyDarkTheme()
{
    instance()->setDarkPalette();
    instance()->m_currentTheme = DarkTheme;
    emit instance()->themeChanged(DarkTheme);
}

void ThemeManager::applyLightTheme()
{
    instance()->setLightPalette();
    instance()->m_currentTheme = LightTheme;
    emit instance()->themeChanged(LightTheme);
}

void ThemeManager::applyBlueTheme()
{
    instance()->setBluePalette();
    instance()->m_currentTheme = BlueTheme;
    emit instance()->themeChanged(BlueTheme);
}

void ThemeManager::applyGreenTheme()
{
    instance()->setGreenPalette();
    instance()->m_currentTheme = GreenTheme;
    emit instance()->themeChanged(GreenTheme);
}

void ThemeManager::applyPurpleTheme()
{
    instance()->setPurplePalette();
    instance()->m_currentTheme = PurpleTheme;
    emit instance()->themeChanged(PurpleTheme);
}

void ThemeManager::cycleTheme()
{
    Theme current = instance()->m_currentTheme;
    Theme next = static_cast<Theme>((current + 1) % 5);
    applyTheme(next);
}

void ThemeManager::applyTheme(Theme theme)
{
    switch (theme) {
        case DarkTheme:
            applyDarkTheme();
            break;
        case LightTheme:
            applyLightTheme();
            break;
        case BlueTheme:
            applyBlueTheme();
            break;
        case GreenTheme:
            applyGreenTheme();
            break;
        case PurpleTheme:
            applyPurpleTheme();
            break;
    }
}

void ThemeManager::setDarkPalette()
{
    QPalette darkPalette;
    
    // Window colors
    darkPalette.setColor(QPalette::Window, QColor(45, 45, 45));
    darkPalette.setColor(QPalette::WindowText, QColor(255, 255, 255));
    
    // Base colors (text input backgrounds)
    darkPalette.setColor(QPalette::Base, QColor(35, 35, 35));
    darkPalette.setColor(QPalette::AlternateBase, QColor(55, 55, 55));
    
    // Text colors
    darkPalette.setColor(QPalette::Text, QColor(255, 255, 255));
    darkPalette.setColor(QPalette::BrightText, QColor(255, 0, 0));
    
    // Button colors
    darkPalette.setColor(QPalette::Button, QColor(60, 60, 60));
    darkPalette.setColor(QPalette::ButtonText, QColor(255, 255, 255));
    
    // Highlight colors
    darkPalette.setColor(QPalette::Highlight, QColor(14, 99, 156));
    darkPalette.setColor(QPalette::HighlightedText, QColor(255, 255, 255));
    
    // Disabled colors
    darkPalette.setColor(QPalette::Disabled, QPalette::WindowText, QColor(127, 127, 127));
    darkPalette.setColor(QPalette::Disabled, QPalette::Text, QColor(127, 127, 127));
    darkPalette.setColor(QPalette::Disabled, QPalette::ButtonText, QColor(127, 127, 127));
    
    QApplication::setPalette(darkPalette);
    
    // Set global stylesheet for modern dark theme
    QString darkStyle = R"(
        QMainWindow {
            background-color: #2d2d30;
            color: #ffffff;
        }
        QMenuBar {
            background-color: #2d2d30;
            color: #ffffff;
            border-bottom: 1px solid #3e3e42;
        }
        QMenuBar::item {
            background-color: transparent;
            padding: 5px 10px;
        }
        QMenuBar::item:selected {
            background-color: #3e3e42;
        }
        QMenu {
            background-color: #2d2d30;
            color: #ffffff;
            border: 1px solid #3e3e42;
        }
        QMenu::item {
            padding: 5px 20px;
        }
        QMenu::item:selected {
            background-color: #007ACC;
        }
        QToolBar {
            background-color: #2d2d30;
            border: none;
            spacing: 3px;
        }
        QToolBar::handle {
            background-color: #3e3e42;
        }
        QStatusBar {
            background-color: #007ACC;
            color: #ffffff;
        }
        QTabWidget::pane {
            border: 1px solid #3e3e42;
            background-color: #1e1e1e;
        }
        QTabWidget::tab-bar {
            alignment: left;
        }
        QTabBar::tab {
            background-color: #2d2d30;
            color: #ffffff;
            padding: 8px 12px;
            margin-right: 2px;
            border-top-left-radius: 4px;
            border-top-right-radius: 4px;
        }
        QTabBar::tab:selected {
            background-color: #1e1e1e;
            border-bottom: 2px solid #007ACC;
        }
        QTabBar::tab:hover {
            background-color: #3e3e42;
        }
        QSplitter::handle {
            background-color: #3e3e42;
        }
        QSplitter::handle:horizontal {
            width: 3px;
        }
        QSplitter::handle:vertical {
            height: 3px;
        }
        QScrollBar:vertical {
            background-color: #2d2d30;
            width: 12px;
            border: none;
        }
        QScrollBar::handle:vertical {
            background-color: #555555;
            border-radius: 6px;
            min-height: 20px;
        }
        QScrollBar::handle:vertical:hover {
            background-color: #666666;
        }
        QScrollBar::add-line:vertical, QScrollBar::sub-line:vertical {
            border: none;
            background: none;
        }
        QScrollBar:horizontal {
            background-color: #2d2d30;
            height: 12px;
            border: none;
        }
        QScrollBar::handle:horizontal {
            background-color: #555555;
            border-radius: 6px;
            min-width: 20px;
        }
        QScrollBar::handle:horizontal:hover {
            background-color: #666666;
        }
        QScrollBar::add-line:horizontal, QScrollBar::sub-line:horizontal {
            border: none;
            background: none;
        }
    )";
    
    qApp->setStyleSheet(darkStyle);
}

void ThemeManager::setLightPalette()
{
    QPalette lightPalette;
    
    // Window colors
    lightPalette.setColor(QPalette::Window, QColor(240, 240, 240));
    lightPalette.setColor(QPalette::WindowText, QColor(0, 0, 0));
    
    // Base colors
    lightPalette.setColor(QPalette::Base, QColor(255, 255, 255));
    lightPalette.setColor(QPalette::AlternateBase, QColor(245, 245, 245));
    
    // Text colors
    lightPalette.setColor(QPalette::Text, QColor(0, 0, 0));
    lightPalette.setColor(QPalette::BrightText, QColor(255, 0, 0));
    
    // Button colors
    lightPalette.setColor(QPalette::Button, QColor(225, 225, 225));
    lightPalette.setColor(QPalette::ButtonText, QColor(0, 0, 0));
    
    // Highlight colors
    lightPalette.setColor(QPalette::Highlight, QColor(76, 163, 224));
    lightPalette.setColor(QPalette::HighlightedText, QColor(255, 255, 255));
    
    QApplication::setPalette(lightPalette);
    qApp->setStyleSheet("");
}

void ThemeManager::setBluePalette()
{
    QPalette bluePalette;
    
    // Window colors
    bluePalette.setColor(QPalette::Window, QColor(25, 35, 45));
    bluePalette.setColor(QPalette::WindowText, QColor(200, 220, 255));
    
    // Base colors
    bluePalette.setColor(QPalette::Base, QColor(15, 25, 35));
    bluePalette.setColor(QPalette::AlternateBase, QColor(35, 45, 55));
    
    // Text colors
    bluePalette.setColor(QPalette::Text, QColor(200, 220, 255));
    bluePalette.setColor(QPalette::BrightText, QColor(255, 100, 100));
    
    // Button colors
    bluePalette.setColor(QPalette::Button, QColor(40, 60, 80));
    bluePalette.setColor(QPalette::ButtonText, QColor(200, 220, 255));
    
    // Highlight colors
    bluePalette.setColor(QPalette::Highlight, QColor(50, 120, 200));
    bluePalette.setColor(QPalette::HighlightedText, QColor(255, 255, 255));
    
    QApplication::setPalette(bluePalette);
    
    QString blueStyle = R"(
        QMainWindow { background-color: #192330; }
        QMenuBar { background-color: #192330; color: #c8dcff; }
        QStatusBar { background-color: #3278c8; }
        QTabBar::tab:selected { border-bottom: 2px solid #3278c8; }
    )";
    
    qApp->setStyleSheet(blueStyle);
}

void ThemeManager::setGreenPalette()
{
    QPalette greenPalette;
    
    // Window colors
    greenPalette.setColor(QPalette::Window, QColor(25, 45, 25));
    greenPalette.setColor(QPalette::WindowText, QColor(200, 255, 200));
    
    // Base colors
    greenPalette.setColor(QPalette::Base, QColor(15, 35, 15));
    greenPalette.setColor(QPalette::AlternateBase, QColor(35, 55, 35));
    
    // Text colors
    greenPalette.setColor(QPalette::Text, QColor(200, 255, 200));
    greenPalette.setColor(QPalette::BrightText, QColor(255, 100, 100));
    
    // Button colors
    greenPalette.setColor(QPalette::Button, QColor(40, 80, 40));
    greenPalette.setColor(QPalette::ButtonText, QColor(200, 255, 200));
    
    // Highlight colors
    greenPalette.setColor(QPalette::Highlight, QColor(50, 200, 50));
    greenPalette.setColor(QPalette::HighlightedText, QColor(255, 255, 255));
    
    QApplication::setPalette(greenPalette);
    
    QString greenStyle = R"(
        QMainWindow { background-color: #192d19; }
        QMenuBar { background-color: #192d19; color: #c8ffc8; }
        QStatusBar { background-color: #32c832; }
        QTabBar::tab:selected { border-bottom: 2px solid #32c832; }
    )";
    
    qApp->setStyleSheet(greenStyle);
}

void ThemeManager::setPurplePalette()
{
    QPalette purplePalette;
    
    // Window colors
    purplePalette.setColor(QPalette::Window, QColor(45, 25, 45));
    purplePalette.setColor(QPalette::WindowText, QColor(255, 200, 255));
    
    // Base colors
    purplePalette.setColor(QPalette::Base, QColor(35, 15, 35));
    purplePalette.setColor(QPalette::AlternateBase, QColor(55, 35, 55));
    
    // Text colors
    purplePalette.setColor(QPalette::Text, QColor(255, 200, 255));
    purplePalette.setColor(QPalette::BrightText, QColor(255, 100, 100));
    
    // Button colors
    purplePalette.setColor(QPalette::Button, QColor(80, 40, 80));
    purplePalette.setColor(QPalette::ButtonText, QColor(255, 200, 255));
    
    // Highlight colors
    purplePalette.setColor(QPalette::Highlight, QColor(200, 50, 200));
    purplePalette.setColor(QPalette::HighlightedText, QColor(255, 255, 255));
    
    QApplication::setPalette(purplePalette);
    
    QString purpleStyle = R"(
        QMainWindow { background-color: #2d192d; }
        QMenuBar { background-color: #2d192d; color: #ffc8ff; }
        QStatusBar { background-color: #c832c8; }
        QTabBar::tab:selected { border-bottom: 2px solid #c832c8; }
    )";
    
    qApp->setStyleSheet(purpleStyle);
}
