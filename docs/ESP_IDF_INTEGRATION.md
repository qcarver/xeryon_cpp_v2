# Using Xeryon Library with ESP-IDF EtherCAT/SOEM Project

This guide shows how to integrate the xeryon library with your ESP-IDF project that uses SOEM for EtherCAT communication.

## Quick Start

The xeryon library is now installed in `~/.local/` and can be used by any CMake project.

### Files Installed
- **Header**: `~/.local/include/xeryon/Xeryon.h`
- **Library**: `~/.local/lib/libxeryon.a`
- **CMake Config**: `~/.local/lib/cmake/xeryon/xeryonConfig.cmake`

## Integration Strategy

Since your ESP-IDF project uses EtherCAT/SOEM for communication (not serial), you have two approaches:

### Approach 1: Use Xeryon for Command Generation Only

Use the Xeryon library to generate properly formatted commands and manage state, but override the Serial communication:

```cpp
// In your ESP-IDF main component

#include <xeryon/Xeryon.h>
#include "your_soem_interface.h"

// Custom Serial that uses EtherCAT instead
class EthercatSerial : public Serial {
private:
    // Your SOEM/EtherCAT context
    
public:
    EthercatSerial(const std::string& port, int baudrate) 
        : Serial(port, baudrate) {
        // Initialize EtherCAT instead of serial port
        hSerial = (void*)0x1; // Mark as "open"
    }
    
    void write(const std::string& data) override {
        // Parse command and send via EtherCAT PDO/SDO
        // Example: "X:DPOS=5000" -> send to EtherCAT slave
        sendViaEthercat(data);
    }
    
    std::string readline() override {
        // Read response from EtherCAT
        return readFromEthercat();
    }
};

// Use in your application
void app_main() {
    // Create controller with custom serial
    Xeryon controller("", 115200);
    // Replace Serial with your EtherCAT implementation
    delete controller.ser;
    controller.ser = new EthercatSerial("", 115200);
    
    // Use Xeryon API normally
    Axis* xAxis = controller.addAxis("XLS_1N_312", 'X');
    xAxis->setUnits(Units::mm);
    xAxis->setDPOS(5.0);
}
```

### Approach 2: Use Xeryon as Pure Command Library

If you already have EtherCAT PDO mapping established, you can use Xeryon classes for calculations and state management without the communication layer:

```cpp
#include <xeryon/Xeryon.h>

// Create axis for command formatting and unit conversion
Axis* createAxis(char letter) {
    Xeryon* controller = new Xeryon("", 115200);
    Axis* axis = controller->addAxis("XLS_1N_312", letter);
    axis->setUnits(Units::mm);
    return axis;
}

void ethercat_task() {
    Axis* xAxis = createAxis('X');
    
    // Use for unit conversion
    double mm_pos = 5.0;
    double encoder_units = xAxis->convertUnitsToEncoder(mm_pos, Units::mm);
    
    // Send encoder_units via your EtherCAT PDO
    set_ethercat_target_position(encoder_units);
    
    // Read position from EtherCAT and convert back
    double enc_pos = get_ethercat_current_position();
    double mm_current = xAxis->convertEncoderUnitsToUnits(enc_pos, Units::mm);
}
```

## Adding to Your ESP-IDF Project

### Method 1: Link Installed Library

In your main component's `CMakeLists.txt`:

```cmake
# Add path to find xeryon
list(APPEND CMAKE_PREFIX_PATH "$ENV{HOME}/.local")

# Find package
find_package(xeryon REQUIRED)

# Register your component
idf_component_register(
    SRCS "main.cpp" "soem_interface.cpp"
    INCLUDE_DIRS "."
    REQUIRES ... # your other dependencies
)

# Link xeryon
target_link_libraries(${COMPONENT_LIB} PRIVATE xeryon::xeryon)
```

### Method 2: Vendor the Library (Recommended for ESP-IDF)

Copy the library into your ESP-IDF project structure:

```bash
#!/bin/bash
# Copy xeryon library to ESP-IDF components

XERYON_COMPONENT="../soem-poe32/components/xeryon"

mkdir -p ${XERYON_COMPONENT}/include/xeryon
mkdir -p ${XERYON_COMPONENT}/lib

# Copy files
cp ~/.local/include/xeryon/Xeryon.h ${XERYON_COMPONENT}/include/xeryon/
cp ~/.local/lib/libxeryon.a ${XERYON_COMPONENT}/lib/

# Create component CMakeLists.txt
cat > ${XERYON_COMPONENT}/CMakeLists.txt << 'EOF'
idf_component_register(
    INCLUDE_DIRS "include"
)

# Add the prebuilt library
add_prebuilt_library(xeryon_lib 
    "${CMAKE_CURRENT_SOURCE_DIR}/lib/libxeryon.a"
    REQUIRES pthread
)

target_link_libraries(${COMPONENT_LIB} INTERFACE xeryon_lib)
EOF

echo "Xeryon component created at ${XERYON_COMPONENT}"
```

## Example ESP-IDF Main Application

```cpp
#include <stdio.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include <xeryon/Xeryon.h>
#include "ethercat.h" // Your SOEM header

// Map Xeryon commands to EtherCAT PDOs
void sendXeryonCommandViaEthercat(const std::string& command) {
    // Parse command like "X:DPOS=5000"
    // Extract axis, command type, and value
    // Map to appropriate EtherCAT PDO
    
    // Example pseudo-code:
    // if (command.find("DPOS") != std::string::npos) {
    //     int32_t target = parseValue(command);
    //     ec_slave[0].outputs[PDO_TARGET_POSITION] = target;
    // }
}

// Override Serial class for EtherCAT
class EthercatSerial : public Serial {
public:
    EthercatSerial(const std::string& port, int baudrate) 
        : Serial(port, baudrate) {
        hSerial = (void*)0x1; // Mark as open
    }
    
    void write(const std::string& data) override {
        sendXeryonCommandViaEthercat(data);
    }
    
    std::string readline() override {
        // Return status from EtherCAT PDO inputs
        return "";
    }
};

extern "C" void app_main(void)
{
    printf("Initializing Xeryon with EtherCAT...\n");
    
    // Initialize your EtherCAT master
    // ec_init("eth0");
    // ec_config_init(FALSE);
    // ec_configdc();
    // ec_config_map(&IOmap);
    
    // Create Xeryon controller
    Xeryon controller("", 115200);
    delete controller.ser;
    controller.ser = new EthercatSerial("", 115200);
    
    // Add axes
    Axis* xAxis = controller.addAxis("XLS_1N_312", 'X');
    Axis* yAxis = controller.addAxis("XLS_1N_312", 'Y');
    
    controller.start(true); // External thread mode
    
    xAxis->setUnits(Units::mm);
    yAxis->setUnits(Units::mm);
    
    // Main control loop
    while(1) {
        // High-level commands
        xAxis->setDPOS(10.0); // Move to 10mm
        yAxis->setDPOS(5.0);  // Move to 5mm
        
        // Get current positions
        double x_pos = xAxis->getEPOS();
        double y_pos = yAxis->getEPOS();
        
        printf("Position X: %.3f mm, Y: %.3f mm\n", x_pos, y_pos);
        
        vTaskDelay(pdMS_TO_TICKS(100));
    }
}
```

## Key Xeryon API Methods for Your Use Case

```cpp
// Position control
axis->setDPOS(double mm);           // Move to absolute position
axis->getDPOS();                    // Get target position
axis->getEPOS();                    // Get current encoder position

// Scanning
axis->startScan(int direction);     // Start continuous scan
axis->stopScan();                   // Stop scan

// Index/Homing
axis->findIndex(bool wait);         // Find reference index

// Units
axis->setUnits(Units::mm);          // Set working units
axis->convertUnitsToEncoder(val);   // Convert mm to encoder units
axis->convertEncoderUnitsToUnits(val); // Convert encoder to mm

// Speed
axis->setSpeed(double speed);       // Set movement speed

// Status checks
axis->isMotorOn();
axis->isPositionReached();
axis->isScanning();
axis->isAtLeftEnd();
axis->isAtRightEnd();

// Settings
axis->setSetting(tag, value);       // Set motor parameters
axis->getSetting(tag);              // Read parameters
```

## Troubleshooting

1. **Library not found**: Make sure `~/.local/lib/cmake/xeryon` exists and add `-DCMAKE_PREFIX_PATH=$HOME/.local` to cmake command

2. **Include errors**: Use `#include <xeryon/Xeryon.h>` (not `#include "Xeryon.h"`)

3. **Linking errors**: Ensure `target_link_libraries` includes `xeryon::xeryon`

4. **ESP-IDF specific**: You may need to add `-pthread` flag if you get threading errors

## Next Steps

1. Install the xeryon library: `cd /home/qcarver/dev/xeryon_cpp_v2 && ./install.sh`
2. Test the library: `cd test_project && ./build.sh`
3. Copy to ESP-IDF project using the vendor script above
4. Implement EtherCAT communication layer
5. Map Xeryon commands to your EtherCAT PDO structure

For questions about specific Xeryon commands or stage configurations, see the stage dictionary in `Xeryon.cpp` (g_stageDictionary).
