#ifndef THEMEMANAGER_H
#define THEMEMANAGER_H

#include <QObject>
#include <QApplication>
#include <QStyleFactory>
#include <QPalette>
#include <QColor>

class ThemeManager : public QObject
{
    Q_OBJECT

public:
    enum Theme {
        DarkTheme,
        LightTheme,
        BlueTheme,
        GreenTheme,
        PurpleTheme
    };

    static ThemeManager* instance();
    static void applyDarkTheme();
    static void applyLightTheme();
    static void applyBlueTheme();
    static void applyGreenTheme();
    static void applyPurpleTheme();
    static void cycleTheme();
    static void applyTheme(Theme theme);
    
    Theme currentTheme() const { return m_currentTheme; }

signals:
    void themeChanged(Theme theme);

private:
    explicit ThemeManager(QObject *parent = nullptr);
    static ThemeManager* s_instance;
    
    void setDarkPalette();
    void setLightPalette();
    void setBluePalette();
    void setGreenPalette();
    void setPurplePalette();
    
    Theme m_currentTheme;
};

#endif // THEMEMANAGER_H
