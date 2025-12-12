# Xeryon Test Project

This test project demonstrates how to use the installed xeryon library in your own projects.

## Building the Test

```bash
cd test_project
mkdir -p build && cd build
cmake ..
cmake --build .
```

## Running the Test

```bash
./build/xeryon_test
```

Note: The current implementation uses stub serial communication. You'll see output like:
```
Serial::open() - Stub implementation. Override for your platform.
Port: COM6, Baudrate: 115200
Serial::write() - Stub: ...
```

This is expected behavior on Linux. To integrate with your actual hardware:

1. **For EtherCAT/SOEM**: Override the `Serial` class with your EtherCAT communication
2. **For ESP-IDF**: Implement the communication layer in your ESP32 component

## Integration with Your ESP-IDF Project (soem-poe32)

Assuming your project structure is:
```
dev/
├── xeryon_cpp_v2/          # This library
└── soem-poe32/             # Your ESP-IDF project
```

### Option 1: Direct CMake Integration

In your ESP-IDF component's `CMakeLists.txt`:

```cmake
# Find the xeryon library
list(APPEND CMAKE_PREFIX_PATH "$ENV{HOME}/.local")
find_package(xeryon REQUIRED)

# Register your component
idf_component_register(
    SRCS "main.cpp"
    INCLUDE_DIRS "."
)

# Link xeryon library
target_link_libraries(${COMPONENT_LIB} PRIVATE xeryon::xeryon)
```

### Option 2: Copy Library to ESP-IDF Components

```bash
# Create a component wrapper
mkdir -p ../soem-poe32/components/xeryon
cp ~/.local/include/xeryon/Xeryon.h ../soem-poe32/components/xeryon/include/
cp ~/.local/lib/libxeryon.a ../soem-poe32/components/xeryon/

# Create component CMakeLists.txt
cat > ../soem-poe32/components/xeryon/CMakeLists.txt << 'EOF'
idf_component_register(
    INCLUDE_DIRS "include"
)

# Add prebuilt library
add_prebuilt_library(xeryon_prebuilt "${CMAKE_CURRENT_SOURCE_DIR}/libxeryon.a")
target_link_libraries(${COMPONENT_LIB} INTERFACE xeryon_prebuilt)
EOF
```

## Custom Serial Implementation for ESP32

Create a custom serial class in your ESP-IDF project:

```cpp
#include <xeryon/Xeryon.h>
#include "driver/uart.h"

class ESP32Serial : public Serial {
public:
    ESP32Serial(const std::string& port, int baudrate) 
        : Serial(port, baudrate) {
        // Initialize ESP32 UART or your EtherCAT/SOEM interface
        uart_config_t uart_config = {
            .baud_rate = baudrate,
            .data_bits = UART_DATA_8_BITS,
            .parity = UART_PARITY_DISABLE,
            .stop_bits = UART_STOP_BITS_1,
            .flow_ctrl = UART_HW_FLOWCTRL_DISABLE
        };
        uart_param_config(UART_NUM_1, &uart_config);
        uart_driver_install(UART_NUM_1, 256, 0, 0, NULL, 0);
    }
    
    void write(const std::string& data) override {
        // Send via UART or EtherCAT
        uart_write_bytes(UART_NUM_1, data.c_str(), data.length());
    }
    
    std::string readline() override {
        // Read from UART or EtherCAT
        uint8_t data[128];
        int len = uart_read_bytes(UART_NUM_1, data, sizeof(data), 100 / portTICK_PERIOD_MS);
        return std::string((char*)data, len);
    }
};
```

Or for EtherCAT/SOEM integration, send commands through your existing SOEM protocol implementation.
