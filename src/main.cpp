#include <QApplication>
#include <QIcon>
#include <QDir>
#include <QCommandLineParser>
#include <QCommandLineOption>
#include "MainWindow.h"
#include "ThemeManager.h"

#ifdef Q_OS_UNIX
#include <unistd.h>
#include <sys/types.h>
#include <sys/stat.h>
#include <fcntl.h>
#include <signal.h>
#endif

// Function to detach from terminal on Unix systems
void detachFromTerminal()
{
#ifdef Q_OS_UNIX
    // Simply ignore SIGHUP signal so closing terminal won't kill the app
    signal(SIGHUP, SIG_IGN);
    signal(SIGTERM, SIG_IGN);
    signal(SIGINT, SIG_IGN);
    
    // Try to create new session if possible (but don't fail if it doesn't work)
    setsid();
#endif
}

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
    
    // Setup command line parser
    QCommandLineParser parser;
    parser.setApplicationDescription("TheShode - Modern Code Editor");
    parser.addHelpOption();
    parser.addVersionOption();
    
    // Add option to stay attached to terminal
    QCommandLineOption attachOption("attach", "Keep attached to terminal (don't detach)");
    parser.addOption(attachOption);
    
    // Add positional argument for directory path
    parser.addPositionalArgument("path", "Directory path to open", "[path]");
    
    // Process command line arguments
    parser.process(app);
    
    // Apply dark theme
    ThemeManager::applyDarkTheme();
    
    // Detach from terminal unless --attach is specified
    if (!parser.isSet(attachOption)) {
        detachFromTerminal();
    }
    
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
