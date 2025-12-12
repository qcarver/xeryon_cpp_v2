# Xeryon C++ Library

A CMake-packaged library for controlling Xeryon motion control systems.

## Version
v1.88

## Building and Installing

### Quick Install to ~/.local

```bash
chmod +x install.sh
./install.sh
```

### Manual Build and Install

```bash
mkdir build && cd build
cmake .. -DCMAKE_INSTALL_PREFIX=$HOME/.local -DCMAKE_BUILD_TYPE=Release
cmake --build . -j$(nproc)
cmake --install .
```

### Build with Examples

```bash
cmake .. -DCMAKE_INSTALL_PREFIX=$HOME/.local -DXERYON_BUILD_EXAMPLES=ON
```

## Using in Your Project

### CMakeLists.txt

```cmake
cmake_minimum_required(VERSION 3.16)
project(MyProject)

# Add ~/.local to search path if needed
list(APPEND CMAKE_PREFIX_PATH "$ENV{HOME}/.local")

# Find the xeryon package
find_package(xeryon REQUIRED)

# Link against your target
add_executable(my_app main.cpp)
target_link_libraries(my_app PRIVATE xeryon::xeryon)
```

### Using with ESP-IDF Project

For ESP-IDF projects, you can reference the installed library:

```cmake
# In your ESP-IDF component's CMakeLists.txt
idf_component_register(
    SRCS "main.cpp"
    INCLUDE_DIRS "."
)

# Add xeryon library
list(APPEND CMAKE_PREFIX_PATH "$ENV{HOME}/.local")
find_package(xeryon REQUIRED)
target_link_libraries(${COMPONENT_LIB} PRIVATE xeryon::xeryon)
```

**Note:** The current implementation uses Windows serial port APIs. For ESP-IDF/Linux usage, you'll need to:
1. Abstract the Serial class to support different platforms
2. Implement ESP32 UART or your EtherCAT/SOEM communication layer
3. Replace Windows.h dependencies

## API Overview

### Main Classes

- `Xeryon`: Main controller class
- `Axis`: Individual axis control
- `Stage`: Stage configuration
- `Serial`: Serial communication (currently Windows-only)

### Key Methods

```cpp
// Initialize controller
Xeryon controller("COM6", 115200);

// Add axes
Axis* axis1 = controller.addAxis("XLS_1N_312", 'X');
Axis* axis2 = controller.addAxis("XLS_1N_312", 'Y');

// Start controller
controller.start();

// Set units
axis1->setUnits(Units::mm);

// Find index
axis1->findIndex(true);

// Move to position
axis1->setDPOS(5.0);

// Start/Stop scanning
axis1->startScan(1);
axis1->stopScan();

// Set speed
axis1->setSpeed(10.0);

// Get position
double pos = axis1->getDPOS();
double epos = axis1->getEPOS();
```

## Integration with EtherCAT/SOEM

For integration with your ESP-IDF EtherCAT project:

1. Use the Xeryon library for command generation and state management
2. Instead of using the Serial class directly, override or replace communication methods
3. Send commands through your SOEM protocol implementation
4. The library provides high-level methods (setDPOS, startScan, etc.) that you can map to EtherCAT PDO/SDO messages

## Files Installed

- Header: `~/.local/include/xeryon/Xeryon.h`
- Library: `~/.local/lib/libxeryon.a` (or .so)
- CMake config: `~/.local/lib/cmake/xeryon/`

## Requirements

- CMake 3.16 or higher
- C++17 compatible compiler
- For ESP-IDF usage: ESP-IDF toolchain

## License

(Add your license information here)
