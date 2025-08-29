#include <QApplication>
#include <QIcon>
#include <QDir>
#include <QCommandLineParser>
#include <QCommandLineOption>
#include "MainWindow.h"
#include "ThemeManager.h"

int main(int argc, char *argv[])
{
    QApplication app(argc, argv);
    
    // Set application properties
    app.setApplicationName("TheShode");
    app.setApplicationVersion("1.0.0");
    app.setOrganizationName("TheShode Editor");
    
    // Set application icon from embedded resource
    app.setWindowIcon(QIcon(":/icons/lauma.webp"));
    
    // Enable dark window frame/border on supported platforms
    app.setAttribute(Qt::AA_UseStyleSheetPropagationInWidgetStyles);
    
    // Apply dark theme
    ThemeManager::applyDarkTheme();
    
    // Setup command line parser
    QCommandLineParser parser;
    parser.setApplicationDescription("TheShode - Modern Code Editor");
    parser.addHelpOption();
    parser.addVersionOption();
    
    // Add positional argument for directory path
    parser.addPositionalArgument("path", "Directory path to open", "[path]");
    
    // Process command line arguments
    parser.process(app);
    
    // Create and show main window
    MainWindow window;
    
    // Check if a path was provided as argument
    const QStringList args = parser.positionalArguments();
    if (!args.isEmpty()) {
        QString path = args.at(0);
        // Convert relative path to absolute path
        QDir dir(path);
        if (dir.exists()) {
            window.setInitialDirectory(dir.absolutePath());
        }
    }
    
    window.show();
    
    return app.exec();
}
