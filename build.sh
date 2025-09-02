#!/bin/bash

# TheShode Build Script
# This script builds TheShode code editor

set -e

echo "🚀 Building TheShode - Modern C++ Code Editor"
echo "=============================================="

# Check if Qt6 is installed
echo "📋 Checking dependencies..."

if ! command -v qmake6 &> /dev/null && ! command -v qmake &> /dev/null; then
    echo "❌ Qt6 not found. Please install Qt6 first:"
    echo "   Ubuntu/Debian: sudo apt install qt6-base-dev qt6-tools-dev"
    echo "   macOS: brew install qt@6"
    echo "   Or download from: https://www.qt.io/download"
    exit 1
fi

if ! command -v cmake &> /dev/null; then
    echo "❌ CMake not found. Please install CMake:"
    echo "   Ubuntu/Debian: sudo apt install cmake"
    echo "   macOS: brew install cmake"
    exit 1
fi

echo "✅ Dependencies found"

# Create build directory
echo "📁 Creating build directory..."
if [ -d "build" ]; then
    echo "🧹 Cleaning existing build directory..."
    rm -rf build
fi
mkdir build
cd build

# Configure with CMake
echo "⚙️  Configuring with CMake..."
if command -v qmake6 &> /dev/null; then
    # Qt6 is available via qmake6
    QT_PATH=$(dirname $(dirname $(which qmake6)))
    cmake -DCMAKE_PREFIX_PATH="$QT_PATH" ..
elif [ -d "/opt/homebrew/opt/qt@6" ]; then
    # macOS Homebrew Qt6
    cmake -DCMAKE_PREFIX_PATH="/opt/homebrew/opt/qt@6" ..
elif [ -d "/usr/lib/qt6" ]; then
    # Linux system Qt6
    cmake -DCMAKE_PREFIX_PATH="/usr/lib/qt6" ..
else
    # Try default
    cmake ..
fi

# Build
echo "🔨 Building TheShode..."
if command -v nproc &> /dev/null; then
    # Linux
    make -j$(nproc)
elif command -v sysctl &> /dev/null; then
    # macOS
    make -j$(sysctl -n hw.ncpu)
else
    # Fallback
    make -j4
fi

echo ""
echo "✅ Build completed successfully!"

# Create a simple AppDir structure for Linux distribution
if [[ "$OSTYPE" == "linux-gnu"* ]]; then
    echo "📦 Creating AppDir structure for distribution..."
    
    mkdir -p TheShode.AppDir/usr/bin
    mkdir -p TheShode.AppDir/usr/share/applications
    mkdir -p TheShode.AppDir/usr/share/pixmaps
    
    # Copy files
    cp TheShode TheShode.AppDir/usr/bin/
    cp ../theshode.desktop TheShode.AppDir/usr/share/applications/
    cp ../lauma.webp TheShode.AppDir/usr/share/pixmaps/theshode.webp
    
    # Create AppRun script
    cat > TheShode.AppDir/AppRun << 'EOF'
#!/bin/bash
SELF=$(readlink -f "$0")
HERE=${SELF%/*}
export PATH="${HERE}/usr/bin/:${PATH}"
export LD_LIBRARY_PATH="${HERE}/usr/lib/:${LD_LIBRARY_PATH}"
cd "${HERE}/usr/bin"
exec ./TheShode "$@"
EOF
    
    chmod +x TheShode.AppDir/AppRun
    
    # Copy icon to root of AppDir
    cp ../lauma.webp TheShode.AppDir/theshode.webp
    
    # Copy desktop file to root of AppDir
    cp ../theshode.desktop TheShode.AppDir/
    
    echo "✅ AppDir created at: $(pwd)/TheShode.AppDir"
    echo "   You can run the portable version with: ./TheShode.AppDir/AppRun"
fi

echo ""
echo "🎉 TheShode is ready to run!"
echo "   Direct execution: ./TheShode"
if [[ "$OSTYPE" == "linux-gnu"* ]]; then
    echo "   Portable version: ./TheShode.AppDir/AppRun"
fi
echo ""
echo "📚 Features:"
echo "   • File Explorer with right-click context menu"
echo "   • Multi-tab Code Editor with syntax highlighting"
echo "   • Integrated Terminal"
echo "   • Background images/videos in editor"
echo "   • Multiple themes (Dark, Light, Blue, Green, Purple)"
echo "   • Modern dark design"
echo ""
echo "🚀 Enjoy coding with TheShode!"
