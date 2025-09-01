cmake_minimum_required(VERSION 3.16)
project(TheShode VERSION 1.0.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Find Qt6
find_package(Qt6 REQUIRED COMPONENTS Core Widgets Gui Network)

# Enable automatic Qt MOC, UIC, and RCC
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTOUIC ON)
set(CMAKE_AUTORCC ON)

# Source files
set(SOURCES
    src/main.cpp
    src/MainWindow.cpp
    src/FileExplorer.cpp
    src/CodeEditor.cpp
    src/Terminal.cpp
    src/ThemeManager.cpp
    src/SyntaxHighlighter.cpp
    src/ThemeCustomizationDialog.cpp
    src/DiscordRPC.cpp
    src/FindDialog.cpp
)

set(HEADERS
    src/MainWindow.h
    src/FileExplorer.h
    src/CodeEditor.h
    src/Terminal.h
    src/ThemeManager.h
    src/SyntaxHighlighter.h
    src/ThemeCustomizationDialog.h
    src/DiscordRPC.h
    src/FindDialog.h
)

# Resource files
set(RESOURCES
    resources.qrc
)

# Create executable
add_executable(TheShode WIN32 ${SOURCES} ${HEADERS} ${RESOURCES})

# Link Qt libraries
target_link_libraries(TheShode Qt6::Core Qt6::Widgets Qt6::Gui Qt6::Network)

# Link system libraries for PTY support on Linux
if(UNIX AND NOT APPLE)
    target_link_libraries(TheShode util)
endif()

# Set target properties
set_target_properties(TheShode PROPERTIES
    WIN32_EXECUTABLE TRUE
    MACOSX_BUNDLE TRUE
)

# Installation rules
install(TARGETS TheShode
    BUNDLE DESTINATION .
    RUNTIME DESTINATION bin
)

# For Linux, also install a desktop file
if(UNIX AND NOT APPLE)
    install(FILES lauma.webp DESTINATION share/pixmaps RENAME theshode.webp)
    install(FILES theshode.desktop DESTINATION share/applications)
endif()
