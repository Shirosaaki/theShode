# TheShode - Modern C++ Code Editor

A modern, feature-rich code editor built with C++ and Qt6, inspired by VSCode with a dark modern design.

## Features

- **File Explorer**: Navigate through files and folders with a tree view
- **Code Editor**: Multi-tab code editor with syntax highlighting
- **Integrated Terminal**: Built-in terminal with command history and multiple shell support
- **Background Media**: Set images or videos as background in the code editor
- **Theme System**: Multiple themes (Dark, Light, Blue, Green, Purple) with easy switching
- **Syntax Highlighting**: Support for C++, Python, JavaScript, JSON, XML, and more
- **Modern UI**: Dark theme with customizable colors and modern design

## Context Menu Features

Right-click in the file explorer to:
- Create new files
- Create new folders
- Delete files/folders
- Rename files/folders

## Background Media Support

You can set images or videos as background in the code editor:
- Supported image formats: JPG, JPEG, PNG, BMP, TIFF
- Supported video formats: GIF, WebP, MP4, AVI, MOV
- Background controls appear when you open a file
- Code remains fully readable with transparency overlay

## Requirements

- Qt6 (Core, Widgets, Gui modules)
- CMake 3.16+
- C++17 compatible compiler (GCC, Clang, or MSVC)
- Linux/macOS/Windows

## Building

### Linux (Ubuntu/Debian)
```bash
# Install Qt6 and dependencies
sudo apt update
sudo apt install qt6-base-dev qt6-tools-dev cmake build-essential

# Clone and build
cd TheShode
mkdir build && cd build
cmake ..
make -j$(nproc)

# Run
./TheShode
```

### macOS
```bash
# Install Qt6 using Homebrew
brew install qt@6 cmake

# Build
cd TheShode
mkdir build && cd build
cmake -DCMAKE_PREFIX_PATH=/opt/homebrew/opt/qt@6 ..
make -j$(sysctl -n hw.ncpu)

# Run
./TheShode
```

### Windows (with Qt6 installed)
```cmd
# From Qt6 command prompt
cd TheShode
mkdir build && cd build
cmake -DCMAKE_PREFIX_PATH=C:\Qt\6.x.x\msvc2019_64 ..
cmake --build . --config Release

# Run
Release\TheShode.exe
```

## Quick Start

1. **Open a folder**: File → Open Folder or Ctrl+Shift+O
2. **Create files**: Right-click in file explorer → New File
3. **Edit code**: Double-click files to open in editor tabs
4. **Use terminal**: Built-in terminal at the bottom
5. **Change themes**: View → Change Theme
6. **Set background**: Open a file, use background controls at top

## Keyboard Shortcuts

- `Ctrl+N` - New File
- `Ctrl+O` - Open File
- `Ctrl+Shift+O` - Open Folder
- `Ctrl+S` - Save File
- `Ctrl+Shift+S` - Save As
- `Ctrl+Shift+E` - Toggle File Explorer
- `Ctrl+\`` - Toggle Terminal
- `Ctrl+Q` - Exit

## File Extensions Supported

- **C/C++**: .c, .cpp, .cc, .cxx, .h, .hpp
- **Python**: .py
- **JavaScript/TypeScript**: .js, .ts, .jsx, .tsx
- **Web**: .html, .htm, .xml
- **Data**: .json
- **And more**: Generic syntax highlighting for other files

## Architecture

The project is organized into several key components:

- `MainWindow`: Main application window and layout management
- `FileExplorer`: File system browser with context menu operations
- `CodeEditor`: Text editor with line numbers, syntax highlighting, and background media
- `Terminal`: Integrated terminal emulator with command history
- `SyntaxHighlighter`: Language-specific syntax highlighting
- `ThemeManager`: Theme system for customizing appearance

## Customization

The editor supports extensive customization:
- Multiple color themes
- Configurable background media in code editor
- Resizable panels and splitters
- Font and size preferences (in code)

## Contributing

Feel free to contribute to TheShode! Areas for improvement:
- Additional language support for syntax highlighting
- More themes and customization options
- Plugin system
- Advanced find/replace functionality
- Git integration

## License

This project is open source and available under the MIT License.

## Screenshots

The editor features a modern dark theme by default with:
- Clean, professional interface
- Syntax-highlighted code editing
- Integrated file management
- Built-in terminal
- Customizable backgrounds
- Multiple theme options

Enjoy coding with TheShode! 🚀
