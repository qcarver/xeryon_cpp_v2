#include <xeryon/Xeryon.h>

int main() {
    // Create controller instance (COM port not used in Linux stub, but kept for compatibility)
    Xeryon linController("COM6", 115200);
    
    // Add axes - see g_stageDictionary in Xeryon.cpp for available stage types
    Axis* linAxis1 = linController.addAxis("XLS_1N_312", 'X');
    Axis* linAxis2 = linController.addAxis("XLS_1N_312", 'Y');
    
    // Start the controller
    linController.start();
    
    // Set units to millimeters
    linAxis1->setUnits(Units::mm);
    linAxis2->setUnits(Units::mm);
    
    // Find index positions
    linAxis1->findIndex(true);
    linAxis2->findIndex(true);
    
    // Move to position 5mm
    linAxis1->setDPOS(5);
    linAxis2->setDPOS(5);
    
    return 0;
}
