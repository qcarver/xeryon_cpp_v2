# Xeryon Library - Quick Reference

## Installation
```bash
cd /home/qcarver/dev/xeryon_cpp_v2
./install.sh
```

## Using in CMake Project
```cmake
list(APPEND CMAKE_PREFIX_PATH "$ENV{HOME}/.local")
find_package(xeryon REQUIRED)
target_link_libraries(your_target PRIVATE xeryon::xeryon)
```

## Basic Usage
```cpp
#include <xeryon/Xeryon.h>

// Create controller
Xeryon controller("COM6", 115200);
Axis* xAxis = controller.addAxis("XLS_1N_312", 'X');
controller.start();

// Configure
xAxis->setUnits(Units::mm);
xAxis->findIndex(true);

// Move
xAxis->setDPOS(5.0);              // Move to 5mm
xAxis->setSpeed(10.0);            // Set speed
xAxis->step(2.0);                 // Relative move +2mm

// Scan
xAxis->startScan(1);              // Start forward scan
xAxis->stopScan();                // Stop

// Status
double pos = xAxis->getEPOS();    // Current position
bool reached = xAxis->isPositionReached();
bool scanning = xAxis->isScanning();
```

## Available Stage Types
Linear (XLS/XLA):
- `XLS_1N_312`, `XLS_1N_78`, `XLS_1N_5`, `XLS_1N_1`
- `XLS_3N_312`, `XLS_5N_312`
- `XLA_1N_312`, `XLA_5N_312`, `XLA_10N_312`

Rotary (XRT):
- `XRTU_25_109`, `XRTU_25_49`, `XRTU_30_109`
- See Xeryon.cpp for complete list

## Units
`Units::mm`, `Units::mu`, `Units::nm`, `Units::deg`, `Units::rad`, `Units::enc`

## ESP-IDF Integration
```cpp
// Override Serial for EtherCAT
class EthercatSerial : public Serial {
public:
    EthercatSerial(const std::string& port, int baudrate) 
        : Serial(port, baudrate) { /* init EtherCAT */ }
    
    void write(const std::string& data) override {
        // Send via EtherCAT PDO/SDO
    }
    
    std::string readline() override {
        // Read from EtherCAT
    }
};

// Use in ESP-IDF
controller.ser = new EthercatSerial("", 115200);
```

## Key Methods

**Movement:**
- `setDPOS(double)` - Absolute position
- `step(double)` - Relative position  
- `setSpeed(double)` - Set speed
- `move(int)` - Move by encoder units

**Scanning:**
- `startScan(direction, execTime, untilLimit)`
- `stopScan()`

**Homing:**
- `findIndex(forceWaiting, direction)`

**Status:**
- `getEPOS()` - Current position
- `getDPOS()` - Target position
- `isPositionReached()`
- `isScanning()`
- `isMotorOn()`

**Configuration:**
- `setUnits(Units)`
- `setSetting(tag, value)`
- `getPTOL(value)` - Position tolerance
- `sendCommand(string)` - Raw command

## Installed Locations
- Headers: `~/.local/include/xeryon/Xeryon.h`
- Library: `~/.local/lib/libxeryon.a`
- CMake: `~/.local/lib/cmake/xeryon/`

## Documentation
- [README.md](README.md) - Full library documentation
- [ESP_IDF_INTEGRATION.md](ESP_IDF_INTEGRATION.md) - ESP-IDF guide
- [PROJECT_SUMMARY.md](PROJECT_SUMMARY.md) - Complete project summary
- [test_project/README.md](test_project/README.md) - Test project

## Troubleshooting
```bash
# Verify installation
ls ~/.local/lib/libxeryon.a
ls ~/.local/include/xeryon/Xeryon.h

# Test build
cd test_project && ./build.sh

# Rebuild library
./install.sh

# Uninstall
rm -rf ~/.local/{lib/libxeryon.*,include/xeryon,lib/cmake/xeryon}
```
