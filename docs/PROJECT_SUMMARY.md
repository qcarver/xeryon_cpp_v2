# Xeryon Library - Project Summary

## What Was Done

Successfully converted the Xeryon C++ project into a CMake-packaged library that can be:
1. Built and installed to `~/.local/`
2. Used by other CMake projects via `find_package(xeryon)`
3. Integrated with ESP-IDF projects for EtherCAT/SOEM communication

## Key Changes

### 1. Platform Independence
- Removed hard Windows dependency
- Added conditional compilation for Windows vs Linux/ESP32
- Created stub Serial implementation for Linux (to be replaced with EtherCAT/SOEM)
- Made Serial class virtual to allow custom implementations

### 2. CMake Library Structure
- Created proper library target with install rules
- Added CMake package config files for easy integration
- Set up proper include directories and namespacing (`xeryon::xeryon`)
- Version management (v1.88.0)

### 3. Installation
- Installs to `~/.local/` by default (user-level, no sudo needed)
- Creates proper directory structure:
  - Headers: `~/.local/include/xeryon/`
  - Library: `~/.local/lib/libxeryon.a`
  - CMake config: `~/.local/lib/cmake/xeryon/`

### 4. Updated Files

**Core Library:**
- `CMakeLists.txt` - Library build configuration with install targets
- `Xeryon.h` - Platform-independent header with virtual Serial class
- `Xeryon.cpp` - Platform-conditional Serial implementation
- `xeryonConfig.cmake.in` - CMake package config template
- `install.sh` - One-command build and install script

**Updated:**
- `main.cpp` - Updated to use installed library (`#include <xeryon/Xeryon.h>`)

**Documentation:**
- `README.md` - Library usage and installation guide
- `ESP_IDF_INTEGRATION.md` - Detailed ESP-IDF/EtherCAT integration guide

**Test Project:**
- `test_project/` - Complete example showing how to use the installed library
  - `CMakeLists.txt` - Uses `find_package(xeryon)`
  - `main.cpp` - Same functionality as original
  - `build.sh` - Quick build script
  - `README.md` - Test project documentation

**Examples:**
- `esp_idf_example.cpp` - ESP-IDF integration example

## Installation & Usage

### Install the Library
```bash
./install.sh
```

This builds and installs to `~/.local/`.

### Test the Installation
```bash
cd test_project
./build.sh
./build/xeryon_test
```

### Use in Your Project

**CMakeLists.txt:**
```cmake
list(APPEND CMAKE_PREFIX_PATH "$ENV{HOME}/.local")
find_package(xeryon REQUIRED)
target_link_libraries(your_target PRIVATE xeryon::xeryon)
```

**Code:**
```cpp
#include <xeryon/Xeryon.h>

Xeryon controller("COM6", 115200);
Axis* axis = controller.addAxis("XLS_1N_312", 'X');
axis->setUnits(Units::mm);
axis->setDPOS(5.0);
```

## ESP-IDF Integration

For your `soem-poe32` project, see `ESP_IDF_INTEGRATION.md` for:
- How to add xeryon library to ESP-IDF components
- Custom Serial implementation using EtherCAT/SOEM
- Mapping Xeryon commands to EtherCAT PDOs
- Complete example application

### Quick ESP-IDF Setup

1. Create component directory:
```bash
mkdir -p ../soem-poe32/components/xeryon/{include/xeryon,lib}
```

2. Copy files:
```bash
cp ~/.local/include/xeryon/Xeryon.h ../soem-poe32/components/xeryon/include/xeryon/
cp ~/.local/lib/libxeryon.a ../soem-poe32/components/xeryon/lib/
```

3. Create component CMakeLists.txt (see ESP_IDF_INTEGRATION.md)

4. Implement EthercatSerial class to override Serial communication

## API Summary

The library provides high-level control methods you need:

### Position Control
- `setDPOS(double mm)` - Move to position
- `getDPOS()` / `getEPOS()` - Get target/current position
- `step(double value)` - Relative move

### Scanning
- `startScan(int direction, double execTime, bool untilLimit)` - Start scan
- `stopScan()` - Stop scan
- `setSpeed(double speed)` - Set scan speed

### Homing/Index
- `findIndex(bool forceWaiting, int direction)` - Find reference position

### Configuration
- `setUnits(Units::mm)` - Set working units (mm, μm, nm, deg, rad, etc.)
- `setSetting(tag, value)` - Configure motor parameters
- `sendCommand(command)` - Send raw commands

### Status
- `isMotorOn()`, `isPositionReached()`, `isScanning()`
- `isAtLeftEnd()`, `isAtRightEnd()`
- `isEncoderValid()`, `isClosedLoop()`

## Key Features

✅ **Platform Independent** - Compiles on Linux (Windows code conditionally compiled)  
✅ **CMake Package** - Easy integration with `find_package()`  
✅ **User Install** - Installs to ~/.local (no root needed)  
✅ **Extensible Serial** - Virtual Serial class for custom communication  
✅ **ESP-IDF Compatible** - Can be integrated as ESP-IDF component  
✅ **Well Documented** - Multiple guides and examples  
✅ **Test Project** - Working example of library usage  

## Files Reference

| File | Purpose |
|------|---------|
| `install.sh` | Build and install library |
| `README.md` | Main documentation |
| `ESP_IDF_INTEGRATION.md` | ESP-IDF integration guide |
| `test_project/` | Working example using installed library |
| `esp_idf_example.cpp` | ESP-IDF code example |
| `Xeryon.h/.cpp` | Main library source |
| `CMakeLists.txt` | Library build config |
| `xeryonConfig.cmake.in` | CMake package config |

## Next Steps

1. ✅ Library is installed and tested
2. ⏭️ Integrate with your `soem-poe32` ESP-IDF project
3. ⏭️ Implement `EthercatSerial` class using your SOEM protocol
4. ⏭️ Map Xeryon commands (setDPOS, startScan, etc.) to EtherCAT PDOs
5. ⏭️ Test with your actual hardware

## Maintenance

To rebuild and reinstall after changes:
```bash
./install.sh
```

To uninstall:
```bash
rm -rf ~/.local/lib/libxeryon.* \
       ~/.local/include/xeryon \
       ~/.local/lib/cmake/xeryon
```

## Notes

- Current Linux implementation uses stub Serial class (prints to console)
- Windows serial code is preserved but conditionally compiled
- For actual hardware, implement custom Serial class or use EtherCAT/SOEM
- Library is header-only friendly but compiled as static lib for performance
- Thread-safe for concurrent axis operations
