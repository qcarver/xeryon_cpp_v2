#!/bin/bash

# Build and install script for xeryon library

BUILD_DIR="build"
INSTALL_PREFIX="${HOME}/.local"

# Colors for output
GREEN='\033[0;32m'
YELLOW='\033[1;33m'
NC='\033[0m' # No Color

echo -e "${GREEN}Building xeryon library...${NC}"

# Create build directory
mkdir -p ${BUILD_DIR}
cd ${BUILD_DIR}

# Configure with CMake
cmake .. \
    -DCMAKE_BUILD_TYPE=Release \
    -DCMAKE_INSTALL_PREFIX=${INSTALL_PREFIX} \
    -DXERYON_BUILD_EXAMPLES=OFF

# Build
cmake --build . -j$(nproc)

# Install
echo -e "${YELLOW}Installing to ${INSTALL_PREFIX}...${NC}"
cmake --install .

echo -e "${GREEN}Installation complete!${NC}"
echo ""
echo "To use in your project, add to your CMakeLists.txt:"
echo "  find_package(xeryon REQUIRED)"
echo "  target_link_libraries(your_target PRIVATE xeryon::xeryon)"
echo ""
echo "You may need to add to your CMake command:"
echo "  -DCMAKE_PREFIX_PATH=\${HOME}/.local"
