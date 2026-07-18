#!/bin/bash
set -e

echo "🔧 Installing IGNIS build dependencies..."

# Update package manager
apt-get update

# Install C++ build essentials
apt-get install -y \
  build-essential \
  g++ \
  cmake \
  git \
  curl \
  wget

echo "✅ Build dependencies installed"
echo ""
echo "📋 Next steps:"
echo "1. Synthetic camera test (no hardware):"
echo "   cd QNX && cmake -S . -B build -DIGNIS_BUILD_QNX_ADAPTER=OFF -DIGNIS_BUILD_TESTS=ON && cmake --build build -j"
echo ""
echo "2. Run core tests:"
echo "   ctest --test-dir build --output-on-failure"
echo ""
echo "3. Run synthetic camera service:"
echo "   ./build/ignis_camera_service --synthetic"
echo ""
echo "For QNX hardware integration, source your QNX SDP environment first."
