#define NOMINMAX
#include <iostream>
#include <fstream>
#include <algorithm>
#include <bitset>
#include <sstream>
#include <cctype>
#include <cmath>
#include <stdexcept>
#include <thread>
#include <map>
#include <vector>
#include "Xeryon.h"

// Platform-specific includes
#ifdef _WIN32
    #include <windows.h>
#endif

// Utility: unitToString
std::string unitToString(Units unit) {
    switch (unit) {
    case Units::mm:    return "mm";
    case Units::mu:    return "mu";
    case Units::nm:    return "nm";
    case Units::inch:  return "inches";
    case Units::minch: return "milli inches";
    case Units::enc:   return "encoder units";
    case Units::rad:   return "radians";
    case Units::mrad:  return "mrad";
    case Units::deg:   return "degrees";
    default:           return "unknown";
    }
}


/* -------------------------------------------------------------------------
 * 2) Stage Implementation
 * -------------------------------------------------------------------------*/
Stage::Stage(bool isLin,
    std::string encResCmd,
    double encRes,
    int spdMult)
    : isLineair(isLin),
    encoderResolutionCommand(encResCmd),
    encoderResolution(encRes),
    speedMultiplier(spdMult),
    amplitudeMultiplier(AMPLITUDE_MULTIPLIER),
    phaseMultiplier(PHASE_MULTIPLIER)
{
}

/* -------------------------------------------------------------------------
 * 3) Serial Implementation
 * -------------------------------------------------------------------------*/

#ifdef _WIN32
// Windows Serial Implementation
Serial::Serial(const std::string& port, int baudrate)
    : hSerial(INVALID_HANDLE_VALUE)
{
    open(port, baudrate);
}
Serial::~Serial() {
    close();
}
bool Serial::isOpen() const {
    return (hSerial != INVALID_HANDLE_VALUE);
}
void Serial::open(const std::string& port, int baudrate) {
    std::string fullPort = "\\\\.\\" + port;
    hSerial = CreateFileA(fullPort.c_str(),
        GENERIC_READ | GENERIC_WRITE,
        0, NULL,
        OPEN_EXISTING,
        FILE_ATTRIBUTE_NORMAL,
        NULL);
    if (hSerial == INVALID_HANDLE_VALUE) {
        std::cerr << "Error opening serial port: " << port << std::endl;
        return;
    }

    DCB dcbSerialParams = { 0 };
    dcbSerialParams.DCBlength = sizeof(dcbSerialParams);
    if (!GetCommState(hSerial, &dcbSerialParams)) {
        std::cerr << "Error getting serial port state" << std::endl;
        close();
        return;
    }

    dcbSerialParams.BaudRate = baudrate;
    dcbSerialParams.ByteSize = 8;
    dcbSerialParams.StopBits = ONESTOPBIT;
    dcbSerialParams.Parity = NOPARITY;
    if (!SetCommState(hSerial, &dcbSerialParams)) {
        std::cerr << "Error setting serial port state" << std::endl;
        close();
        return;
    }

    COMMTIMEOUTS timeouts = { 0 };
    timeouts.ReadIntervalTimeout = 50;
    timeouts.ReadTotalTimeoutConstant = 50;
    timeouts.ReadTotalTimeoutMultiplier = 10;
    timeouts.WriteTotalTimeoutConstant = 50;
    timeouts.WriteTotalTimeoutMultiplier = 10;
    if (!SetCommTimeouts(hSerial, &timeouts)) {
        std::cerr << "Error setting timeouts" << std::endl;
        close();
        return;
    }
}
void Serial::write(const std::string& data) {
    if (!isOpen()) return;
    DWORD bytesWritten = 0;
    ::WriteFile(hSerial, data.c_str(), (DWORD)data.size(), &bytesWritten, NULL);
}
std::string Serial::readline() {
    if (!isOpen()) return "";
    char buffer[256];
    DWORD bytesRead = 0;
    std::string result;
    while (true) {
        if (::ReadFile(hSerial, buffer, 1, &bytesRead, NULL) && bytesRead > 0) {
            if (buffer[0] == '\n') break;
            result += buffer[0];
        }
        else {
            break;
        }
    }
    return result;
}
void Serial::flush() {
    if (!isOpen()) return;
    ::PurgeComm(hSerial, PURGE_RXCLEAR | PURGE_TXCLEAR);
}
void Serial::close() {
    if (isOpen()) {
        ::CloseHandle(hSerial);
        hSerial = INVALID_HANDLE_VALUE;
    }
}

#else
// Stub Implementation for Linux/ESP32
// Override this class or implement your own communication layer (EtherCAT/SOEM)
Serial::Serial(const std::string& port, int baudrate)
    : hSerial(nullptr)
{
    open(port, baudrate);
}

Serial::~Serial() {
    close();
}

bool Serial::isOpen() const {
    return (hSerial != nullptr);
}

void Serial::open(const std::string& port, int baudrate) {
    // TODO: Implement your communication layer here
    // For EtherCAT/SOEM, initialize your connection
    // For now, this is a stub
    std::cerr << "Serial::open() - Stub implementation. Override for your platform." << std::endl;
    std::cerr << "Port: " << port << ", Baudrate: " << baudrate << std::endl;
    // Mark as "open" to allow library to function
    hSerial = (void*)0x1; // Non-null to indicate "open"
}

void Serial::write(const std::string& data) {
    if (!isOpen()) return;
    // TODO: Implement write via your communication layer (EtherCAT/SOEM)
    std::cout << "Serial::write() - Stub: " << data << std::endl;
}

std::string Serial::readline() {
    if (!isOpen()) return "";
    // TODO: Implement read via your communication layer (EtherCAT/SOEM)
    return "";
}

void Serial::flush() {
    if (!isOpen()) return;
    // TODO: Implement flush if needed
}

void Serial::close() {
    if (isOpen()) {
        // TODO: Cleanup your communication layer
        hSerial = nullptr;
    }
}
#endif

static std::map<std::string, Stage> g_stageDictionary = {

    /***************************
    * Linear Stages (XLS)
    ***************************/

    // 1N series
    { "XLS_1N_1250", Stage(true, "XLS1=1250", 1250.0, 1000) },
    { "XLS_1N_312",  Stage(true, "XLS1=312",  312.5,  1000) },
    { "XLS_1N_78",   Stage(true, "XLS1=78",    78.125, 1000) },
    { "XLS_1N_5",    Stage(true, "XLS1=5",     5.0,    1000) },
    { "XLS_1N_1",    Stage(true, "XLS1=1",     1.0,    1000) },

    // 3N series
    { "XLS_3N_1250", Stage(true, "XLS3=1250",1250.0,  1000) },
    { "XLS_3N_312",  Stage(true, "XLS3=312",  312.5,  1000) },
    { "XLS_3N_78",   Stage(true, "XLS3=78",   78.125, 1000) },
    { "XLS_3N_5",    Stage(true, "XLS3=5",    5.0,    1000) },
    { "XLS_3N_1",    Stage(true, "XLS3=1",    1.0,    1000) },

    // 5N series
    { "XLS_5N_1250", Stage(true, "XLS3=1250",1250.0,  1000) },
    { "XLS_5N_312",  Stage(true, "XLS3=312",  312.5,  1000) },
    { "XLS_5N_78",   Stage(true, "XLS3=78",   78.125, 1000) },
    { "XLS_5N_5",    Stage(true, "XLS3=5",    5.0,    1000) },
    { "XLS_5N_1",    Stage(true, "XLS3=1",    1.0,    1000) },

    /***************************
    * Linear Stages (XLA)
    ***************************/

    // 1N series
    { "XLA_1N_1250", Stage(true, "XLA1=1250",1250.0, 1000) },
    { "XLA_1N_312",  Stage(true, "XLA1=312",  312.5,  1000) },
    { "XLA_1N_78",   Stage(true, "XLA1=78",   78.125, 1000) },

    // 5N series
    { "XLA_5N_1250", Stage(true, "XLA3=1250",1250.0,  1000) },
    { "XLA_5N_312",  Stage(true, "XLA3=312",  312.5,  1000) },
    { "XLA_5N_78",   Stage(true, "XLA3=78",   78.125, 1000) },

    // 10N series
    { "XLA_10N_1250",Stage(true, "XLA3=1250",1250.0,  1000) },
    { "XLA_10N_312",  Stage(true, "XLA3=312",  312.5, 1000) },
    { "XLA_10N_78",   Stage(true, "XLA3=78",   78.125, 1000) },

    /***************************
    * Rotation Stages
    ***************************/

    // 25 Series
    { "XRTU_25_109", Stage(false, "XRT1=110", 2.0 * M_PI * 1e6 / 57600.0, 100) },
    { "XRTU_25_49",  Stage(false, "XRT1=50",  2.0 * M_PI * 1e6 / 144000.0, 100) },
    { "XRTU_25_19",  Stage(false, "XRT1=20",  2.0 * M_PI * 1e6 / 360000.0, 100) },
    { "XRTU_25_3",   Stage(false, "XRT1=4",   2.0 * M_PI * 1e6 / 1843200.0, 100) },

    // 30 Series
    { "XRTU_30_109", Stage(false, "XRT1=109", 2.0 * M_PI * 1e6 / 57600.0, 100) },
    { "XRTU_30_49",  Stage(false, "XRT1=49",  2.0 * M_PI * 1e6 / 144000.0, 100) },
    { "XRTU_30_19",  Stage(false, "XRT1=19",  2.0 * M_PI * 1e6 / 360000.0, 100) },
    { "XRTU_30_3",   Stage(false, "XRT1=3",   2.0 * M_PI * 1e6 / 1843200.0, 100) },

    // 40 Series
    { "XRTU_40_109", Stage(false, "XRT1=73",  2.0 * M_PI * 1e6 / 86400.0, 100) },
    { "XRTU_40_49",  Stage(false, "XRT1=47",  2.0 * M_PI * 1e6 / 135000.0, 100) },
    { "XRTU_40_19",  Stage(false, "XRT1=18",  2.0 * M_PI * 1e6 / 345600.0, 100) },
    { "XRTU_40_3",   Stage(false, "XRT1=2",   2.0 * M_PI * 1e6 / 2764800.0, 100) },

    // 60 Series
    { "XRTU_60_109", Stage(false, "XRT3=109", 2.0 * M_PI * 1e6 / 64800.0, 100) },
    { "XRTU_60_49",  Stage(false, "XRT3=49",  2.0 * M_PI * 1e6 / 129600.0, 100) },
    { "XRTU_60_19",  Stage(false, "XRT3=19",  2.0 * M_PI * 1e6 / 324000.0, 100) },
    { "XRTU_60_3",   Stage(false, "XRT3=3",   2.0 * M_PI * 1e6 / 2073600.0, 100) },

    // XRTA (Assuming it remains at the top or can be placed appropriately)
    { "XRTA", Stage(false, "XRTA=109", 2.0 * M_PI * 1e6 / 57600.0, 100) },

    // Older naming conventions 
    { "XRTU_40_73_OLD", Stage(false, "XRTU=73", 2.0 * M_PI * 1e6 / 86400.0, 100) },
    { "XRTU_30_109_OLD", Stage(false, "XRTU=109", 2.0 * M_PI * 1e6 / 57600.0, 100) },
    { "XRTU_40_3_OLD", Stage(false, "XRTU=3", 2.0 * M_PI * 1e6 / 1800000.0, 100) },
};

Axis* Xeryon::addAxis(const std::string& productName, char axis_letter) {
    auto it = g_stageDictionary.find(productName);
    if (it == g_stageDictionary.end()) {
        throw std::runtime_error("No stage found for productName: " + productName);
    }
    return addAxis(it->second, axis_letter);
}

Xeryon::Xeryon(const std::string& COM_port, int baudrate)
    : ser(nullptr),
    COM_port(COM_port),
    baudrate(baudrate),
    stop_thread(false),
    thread(nullptr)
{
}
Xeryon::~Xeryon() {
    stop();
    if (thread && thread->joinable()) {
        thread->join();
        delete thread;
        thread = nullptr;
    }
    if (ser) {
        ser->close();
        delete ser;
        ser = nullptr;
    }
}
bool Xeryon::isSingleAxisSystem() {
    return (axis_list.size() <= 1);
}
void Xeryon::start(bool external_communication_thread,
    const std::string& external_settings_default)
{
    if (axis_list.empty()) {
        throw std::runtime_error("Cannot start the system without stages");
    }
    if (COM_port.empty()) {
        throw std::runtime_error("No COM_port provided");
    }

    try {
        ser = new Serial(COM_port, baudrate);
        ser->flush();
        if (!external_communication_thread) {
            stop_thread = false;
            thread = new std::thread(&Xeryon::processData, this);
        }
        else {
            processData();
        }
    }
    catch (const std::exception& e) {
        std::cerr << "Error connecting to COM " << COM_port << ": " << e.what() << std::endl;
        throw;
    }

    for (auto ax : axis_list) {
        ax->reset();
    }
    std::this_thread::sleep_for(std::chrono::milliseconds(100));
    readSettings(external_settings_default);

    if (AUTO_SEND_SETTINGS) {
        sendMasterSettings();
        for (auto ax : axis_list) {
            ax->sendSettings();
        }
    }
    for (auto ax : axis_list) {
        ax->sendCommand("ENBL=1");
    }
    std::this_thread::sleep_for(std::chrono::milliseconds(100));

}
void Xeryon::stop() {
    for (auto ax : axis_list) {
        ax->sendCommand("ZERO=0");
        ax->sendCommand("STOP=0");
        ax->was_valid_DPOS = false;
    }
    if (ser) {
        ser->close();
    }
    stop_thread = true;
    std::cout << "Program stopped.\n";
}
void Xeryon::stopMovements() {
    for (auto ax : axis_list) {
        ax->sendCommand("STOP=0");
        ax->was_valid_DPOS = false;
    }
}
void Xeryon::reset() {
    for (auto ax : axis_list) {
        ax->reset();
    }
    std::this_thread::sleep_for(std::chrono::milliseconds(200));
    readSettings();
    if (AUTO_SEND_SETTINGS) {
        for (auto ax : axis_list) {
            ax->sendSettings();
        }
    }
}
Axis* Xeryon::addAxis(Stage stage, char axis_letter) {
    Axis* newAxis = new Axis(this, axis_letter, stage);
    axis_list.push_back(newAxis);
    axis_letter_list.push_back(axis_letter);
    return newAxis;
}
std::vector<Axis*> Xeryon::getAllAxis() {
    return axis_list;
}

static inline std::string trim(const std::string& s) {
    size_t start = s.find_first_not_of(" \t\r\n");
    if (start == std::string::npos) return "";
    size_t end = s.find_last_not_of(" \t\r\n");
    return s.substr(start, end - start + 1);
}

void Xeryon::readSettings(const std::string& external_settings_default) {
    std::string path = external_settings_default.empty() ? SETTINGS_FILENAME
        : external_settings_default;

    std::ifstream file(path);
    if (!file.is_open()) {
        std::cerr << "Unable to open settings file: " << path << std::endl;
        return;
    }

    std::string line;
    while (std::getline(file, line)) {
        size_t commentPos = line.find('%');
        if (commentPos != std::string::npos) {
            line.erase(commentPos);
        }
        line = trim(line);
        if (line.empty()) continue;

        size_t eqPos = line.find('=');
        if (eqPos == std::string::npos) {
            std::cerr << "Warning: no '=' in line " << line << std::endl;
            continue;
        }
        std::string key = trim(line.substr(0, eqPos));
        std::string val = trim(line.substr(eqPos + 1));
        if (key.empty() || val.empty()) continue;

        size_t colonPos = key.find(':');
        if (colonPos != std::string::npos) {
            char axisLetter = key[0];
            Axis* ax = getAxis(axisLetter);
            if (!ax) {
                std::cerr << "No axis " << axisLetter << " for line: " << line << std::endl;
                continue;
            }
            std::string actualKey = trim(key.substr(colonPos + 1));
            ax->setSetting(actualKey, val, true, true);
        }
        else {
            if (!isSingleAxisSystem()) {
                setMasterSetting(key, val, true);
            }
            else {
                if (axis_list.empty()) {
                    setMasterSetting(key, val, true);
                }
                else {
                    axis_list[0]->setSetting(key, val, true, true);
                }
            }
        }
    }
    file.close();
}

void Xeryon::setMasterSetting(const std::string& tag, const std::string& value,
    bool fromSettingsFile)
{
    master_settings[tag] = value;
    if (!fromSettingsFile && ser && ser->isOpen()) {
        ser->write(tag + "=" + value + "\n");
    }
    if (tag.find("COM") != std::string::npos) {
        setCOMPort(value);
    }
}
void Xeryon::sendMasterSettings(bool axis) {
    std::string prefix;
    if (axis && !axis_list.empty()) {
        prefix = std::string(1, axis_list[0]->getLetter()) + ":";
    }
    for (auto& kv : master_settings) {
        if (ser && ser->isOpen()) {
            ser->write(prefix + kv.first + "=" + kv.second + "\n");
        }
    }
}
void Xeryon::saveMasterSettings(bool axis) {
    if (!ser) return;
    if (!axis) {
        ser->write("SAVE=0\n");
    }
    else {
        if (!axis_list.empty()) {
            ser->write(std::string(1, axis_list[0]->getLetter()) + ":SAVE=0\n");
        }
    }
}
void Xeryon::setCOMPort(const std::string& com_port) {
    COM_port = com_port;
}
Axis* Xeryon::getAxis(char letter) {
    for (auto ax : axis_list) {
        if (ax->getLetter() == letter) {
            return ax;
        }
    }
    return nullptr;
}
void Xeryon::processData() {
    try {
        while (!stop_thread && ser && ser->isOpen()) {
            int maxLines = 20;
            while (!stop_thread && maxLines > 0 && ser->isOpen()) {
                std::string line = ser->readline();
                if (line.empty()) break;
                size_t colonPos = line.find(':');
                size_t eqPos = line.find('=');
                if (eqPos == std::string::npos) continue;

                if (colonPos != std::string::npos && colonPos < eqPos) {
                    char axisLetter = line[0];
                    Axis* ax = getAxis(axisLetter);
                    if (!ax && !axis_list.empty()) {
                        ax = axis_list[0];
                    }
                    if (ax) {
                        std::string rest = line.substr(colonPos + 1);
                        ax->receiveData(rest);
                    }
                }
                else {
                    if (!axis_list.empty()) {
                        axis_list[0]->receiveData(line);
                    }
                }
                maxLines--;
            }
            std::this_thread::sleep_for(std::chrono::milliseconds(10));
        }
        if (ser) {
            ser->flush();
            ser->close();
        }
        std::cout << "Communication thread ended.\n";
    }
    catch (const std::exception& ex) {
        std::cerr << "Exception in processData: " << ex.what() << std::endl;
    }
}

Axis::Axis(Xeryon* xeryon_object, char axis_letter, Stage stage)
    : xeryon_object(xeryon_object),
    axis_letter(axis_letter),
    stage(stage),
    units(Units::mm),
    update_nb(0),
    was_valid_DPOS(false),
    def_poli_value(std::to_string(DEFAULT_POLI_VALUE)),
    isLogging(false)
{
    axis_data["EPOS"] = 0;
    axis_data["DPOS"] = 0;
    axis_data["STAT"] = 0;
    axis_data["SSPD"] = 0;
    axis_data["TIME"] = 0;
}

bool Axis::findIndex(bool forceWaiting, int direction) {
    std::cout << "Searching index for axis " << axis_letter << std::endl;
    sendCommandInternal("INDX=" + std::to_string(direction));
    was_valid_DPOS = false;
    if (!DISABLE_WAITING || forceWaiting) {
        while (!isEncoderValid()) {
            std::this_thread::sleep_for(std::chrono::milliseconds(10));
        }
    }
    if (isEncoderValid()) {
        std::cout << "Index found for axis " << axis_letter << std::endl;
        return true;
    }
    return false;
}
void Axis::move(int value) {
    int dir = (value > 0 ? 1 : (value < 0 ? -1 : 0));
    sendCommandInternal("MOVE=" + std::to_string(dir));
}
bool Axis::setDPOS(double value, Units differentUnits, bool outputToConsole, bool forceWaiting) {
    std::cout << "Setting DPOS" << std::endl;

    Units useUnits = (differentUnits == Units::mm) ? units : differentUnits;
    int DPOS = (int)convertUnitsToEncoder(value, useUnits);
    sendCommandInternal("DPOS=" + std::to_string(DPOS));
    was_valid_DPOS = true;

    bool error = false;
    if (!DEBUG_MODE && (!DISABLE_WAITING || forceWaiting)) {
        while (true) {
            if (isWithinTol(DPOS) && isPositionReached()) {
                break;
            }
            if (isAtLeftEnd() || isAtRightEnd()) {
                std::cerr << "DPOS out-of-range: " << value << " "
                    << unitToString(useUnits) << "; EPOS " << getEPOS() << std::endl;
                error = true;
                break;
            }
            if (isErrorLimit()) {
                std::cerr << "Position not reached (ELIM triggered)\n";
                error = true;
                break;
            }
            if (isSafetyTimeoutTriggered()) {
                std::cerr << "Position not reached (TOU2 triggered)\n";
                error = true;
                break;
            }
            if (isPositionFailTriggered()) {
                std::cerr << "Position fail (TOU3) triggered\n";
                error = true;
                break;
            }
            if (isThermalProtection1() || isThermalProtection2()) {
                std::cerr << "Thermal protection triggered\n";
                error = true;
                break;
            }
            std::this_thread::sleep_for(std::chrono::milliseconds(10));
        }
    }
    if (outputToConsole && !error && !DISABLE_WAITING) {
        std::cout << "DPOS set to " << value << " " << unitToString(useUnits)
            << " => EPOS: " << getEPOS() << std::endl;
    }
    return true;
}
void Axis::setTRGS(double value) {
    int enc = (int)convertUnitsToEncoder(value, units);
    sendCommandInternal("TRGS=" + std::to_string(enc));
}
void Axis::setTRGW(double value) {
    int enc = (int)convertUnitsToEncoder(value, units);
    sendCommandInternal("TRGW=" + std::to_string(enc));
}
void Axis::setTRGP(double value) {
    int enc = (int)convertUnitsToEncoder(value, units);
    sendCommandInternal("TRGP=" + std::to_string(enc));
}
void Axis::setTRGN(int value) {
    sendCommandInternal("TRGN=" + std::to_string(value));
}
double Axis::getDPOS() {
    return convertEncoderUnitsToUnits(axis_data["DPOS"], units);
}
Units Axis::getUnit() {
    return units;
}
void Axis::step(double value, bool forceWaiting) {
    double stepEnc = convertUnitsToEncoder(value, units);
    int newDpos = was_valid_DPOS ? axis_data["DPOS"] + (int)stepEnc
        : axis_data["EPOS"] + (int)stepEnc;
    if (!stage.isLineair) {
        double encRev = convertUnitsToEncoder(360.0, Units::deg);
        newDpos = newDpos % (int)encRev;
        if (newDpos < 0) newDpos += (int)encRev;
    }
    setDPOS(newDpos, Units::enc, false, forceWaiting);
    if (!DISABLE_WAITING) {
        waitForUpdate();
        std::cout << "Stepped " << value << " " << unitToString(units)
            << "; EPOS: " << getEPOS() << std::endl;
    }
}
double Axis::getEPOS() {
    return convertEncoderUnitsToUnits(axis_data["EPOS"], units);
}
void Axis::setUnits(Units u) {
    units = u;
}
void Axis::startLogging(bool increase_poli) {
    isLogging = true;
    if (increase_poli) {
        xeryon_object->getAllAxis()[0]->setSetting("POLI", "1");
        setSetting("POLI", "1");
    }
    waitForUpdate();
}
std::map<std::string, std::vector<int>> Axis::endLogging(bool convertTimeAndEpos) {
    isLogging = false;
    auto localLogs = logs;
    logs.clear();

    if (convertTimeAndEpos) {
    }
    setSetting("POLI", def_poli_value);
    xeryon_object->getAllAxis()[0]->setSetting("POLI", def_poli_value);
    return localLogs;
}
int Axis::getFrequency() {
    if (axis_data.find("FREQ") == axis_data.end()) return 0;
    return axis_data["FREQ"];
}
void Axis::setSetting(const std::string& tag, const std::string& value,
    bool fromSettingsFile, bool doNotSendThrough)
{
    std::string localTag = tag;
    std::string localValue = value;
    if (fromSettingsFile) {
        localValue = applySettingMultipliers(localTag, value);
        if (localTag.find("MASS") != std::string::npos) {
            localTag = "CFRQ";
        }
    }
    settings[localTag] = localValue;
    if (!doNotSendThrough) {
        sendCommandInternal(localTag + "=" + localValue);
    }
}
void Axis::startScan(int direction, double execTime, bool untilLimit) {
    sendCommandInternal("SCAN=" + std::to_string(direction));
    was_valid_DPOS = false;
    if (execTime > 0) {
        std::this_thread::sleep_for(std::chrono::milliseconds((int)(execTime * 1000)));
        sendCommandInternal("SCAN=0");
    }
    if (untilLimit) {
        waitForUpdate();
        if (direction > 0) {
            while (!isAtRightEnd()) {
                std::this_thread::sleep_for(std::chrono::milliseconds(100));
            }
        }
        else {
            while (!isAtLeftEnd()) {
                std::this_thread::sleep_for(std::chrono::milliseconds(100));
            }
        }
    }
}
void Axis::stopScan() {
    sendCommandInternal("SCAN=0");
    was_valid_DPOS = false;
}

double Axis::userLinearSpeedToMmPerSec(double speed) const
{
    switch (units) {
    case Units::mm:
        return speed;
    case Units::mu:
        return speed * 1e-3;
    case Units::nm:
        return speed * 1e-6;
    case Units::inch:
        return speed * 25.4;
    case Units::minch:
        return speed * 0.0254;
    default:
        throw std::runtime_error("Unsupported or non-linear unit in userLinearSpeedToMmPerSec.");
    }
}

double Axis::userRotationalSpeedToDegPerSec(double speed) const
{
    switch (units) {
    case Units::deg:
        return speed;
    case Units::rad:
        return speed * (180.0 / M_PI);
    case Units::mrad:
        return speed * (180.0 / M_PI) / 1000.0;
    default:
        throw std::runtime_error("Unsupported or non-rotational unit in userRotationalSpeedToDegPerSec.");
    }
}
void Axis::setSpeed(double speed)
{
    if (stage.isLineair)
    {
        double mmPerSec = userLinearSpeedToMmPerSec(speed);
        int sspd = static_cast<int>(mmPerSec * 1000.0);
        setSetting("SSPD", std::to_string(sspd));
    }
    else
    {
        double degPerSec = userRotationalSpeedToDegPerSec(speed);
        int sspd = static_cast<int>(degPerSec * 100.0);
        setSetting("SSPD", std::to_string(sspd));
    }
}



std::string Axis::getSetting(const std::string& tag) {
    auto it = settings.find(tag);
    if (it == settings.end()) return "";
    return it->second;
}
void Axis::setPTOL(int value) {
    setSetting("PTOL", std::to_string(value));
}
void Axis::setPTO2(int value) {
    setSetting("PTO2", std::to_string(value));
}
void Axis::sendCommand(const std::string& command) {
    size_t eqPos = command.find('=');
    if (eqPos == std::string::npos) {
        sendCommandInternal(command);
        return;
    }
    std::string tag = command.substr(0, eqPos);
    std::string val = command.substr(eqPos + 1);
    if (std::find(NOT_SETTING_COMMANDS.begin(), NOT_SETTING_COMMANDS.end(), tag) != NOT_SETTING_COMMANDS.end()) {
        sendCommandInternal(command);
    }
    else {
        setSetting(tag, val);
    }
}
void Axis::reset() {
    sendCommandInternal("RSET=0");
    was_valid_DPOS = false;
}

bool Axis::isThermalProtection1(const std::string& s) {
    return (getStatBitAtIndex(2, s) == "1");
}
bool Axis::isThermalProtection2(const std::string& s) {
    return (getStatBitAtIndex(3, s) == "1");
}
bool Axis::isForceZero(const std::string& s) {
    return (getStatBitAtIndex(4, s) == "1");
}
bool Axis::isMotorOn(const std::string& s) {
    return (getStatBitAtIndex(5, s) == "1");
}
bool Axis::isClosedLoop(const std::string& s) {
    return (getStatBitAtIndex(6, s) == "1");
}
bool Axis::isEncoderAtIndex(const std::string& s) {
    return (getStatBitAtIndex(7, s) == "1");
}
bool Axis::isEncoderValid(const std::string& s) {
    return (getStatBitAtIndex(8, s) == "1");
}
bool Axis::isSearchingIndex(const std::string& s) {
    return (getStatBitAtIndex(9, s) == "1");
}
bool Axis::isPositionReached(const std::string& s) {
    return (getStatBitAtIndex(10, s) == "1");
}
bool Axis::isEncoderError(const std::string& s) {
    return (getStatBitAtIndex(12, s) == "1");
}
bool Axis::isScanning(const std::string& s) {
    return (getStatBitAtIndex(13, s) == "1");
}
bool Axis::isAtLeftEnd(const std::string& s) {
    return (getStatBitAtIndex(14, s) == "1");
}
bool Axis::isAtRightEnd(const std::string& s) {
    return (getStatBitAtIndex(15, s) == "1");
}
bool Axis::isErrorLimit(const std::string& s) {
    return (getStatBitAtIndex(16, s) == "1");
}
bool Axis::isSearchingOptimalFrequency(const std::string& s) {
    return (getStatBitAtIndex(17, s) == "1");
}
bool Axis::isSafetyTimeoutTriggered(const std::string& s) {
    return (getStatBitAtIndex(18, s) == "1");
}
bool Axis::isPositionFailTriggered(const std::string& s) {
    return (getStatBitAtIndex(21, s) == "1");
}

char Axis::getLetter() {
    return axis_letter;
}

double Axis::convertUnitsToEncoder(double value, Units u) {
    if (u == Units::mm) {
        return value * 1e6 / stage.encoderResolution;
    }
    else if (u == Units::mu) {
        return value * 1e3 / stage.encoderResolution;
    }
    else if (u == Units::nm) {
        return value / stage.encoderResolution;
    }
    else if (u == Units::inch) {
        return value * 25.4 * 1e6 / stage.encoderResolution;
    }
    else if (u == Units::minch) {
        return value * 25.4 * 1e3 / stage.encoderResolution;
    }
    else if (u == Units::enc) {
        return value;
    }
    else if (u == Units::mrad) {
        return value * 1e3 / stage.encoderResolution;
    }
    else if (u == Units::rad) {
        return value * 1e6 / stage.encoderResolution;
    }
    else if (u == Units::deg) {
        return value * (2.0 * M_PI) / 360.0 * 1e6 / stage.encoderResolution;
    }
    else {
        xeryon_object->stop();
        throw std::runtime_error("Unexpected unit in convertUnitsToEncoder");
    }
}
double Axis::convertEncoderUnitsToUnits(double encVal, Units u) {
    if (u == Units::mm) {
        return encVal / (1e6 / stage.encoderResolution);
    }
    else if (u == Units::mu) {
        return encVal / (1e3 / stage.encoderResolution);
    }
    else if (u == Units::nm) {
        return encVal / (1.0 / stage.encoderResolution);
    }
    else if (u == Units::inch) {
        return encVal / (25.4 * 1e6 / stage.encoderResolution);
    }
    else if (u == Units::minch) {
        return encVal / (25.4 * 1e3 / stage.encoderResolution);
    }
    else if (u == Units::enc) {
        return encVal;
    }
    else if (u == Units::mrad) {
        return encVal / (1e3 / stage.encoderResolution);
    }
    else if (u == Units::rad) {
        return encVal / (1e6 / stage.encoderResolution);
    }
    else if (u == Units::deg) {
        return encVal / ((2.0 * M_PI) / 360.0 * 1e6 / stage.encoderResolution);
    }
    else {
        xeryon_object->stop();
        throw std::runtime_error("Unexpected unit in convertEncoderUnitsToUnits");
    }
}

void Axis::sendCommandInternal(const std::string& cmd) {
    if (!xeryon_object || !xeryon_object->ser || !xeryon_object->ser->isOpen()) return;
    std::string prefix;
    if (!xeryon_object->isSingleAxisSystem()) {
        prefix = std::string(1, axis_letter) + ":";
    }
    xeryon_object->ser->write(prefix + cmd + "\n");
}
void Axis::waitForUpdate() {
    int waitNb = 3;
    if (settings.find("POLI") != settings.end()) {
        try {
            int poliVal = std::stoi(settings["POLI"]);
            int defaultPoli = std::stoi(def_poli_value);
            if (poliVal > 0 && defaultPoli > 0) {
                waitNb = (waitNb / defaultPoli) * poliVal;
            }
        }
        catch (...) {}
    }
    int startNb = update_nb;
    while ((update_nb - startNb) < waitNb) {
        std::this_thread::sleep_for(std::chrono::milliseconds(10));
    }
}
bool Axis::isWithinTol(int DPOS)
{
    int EPOS = axis_data["EPOS"];
    int diff = std::abs(DPOS - EPOS);
    if (!stage.isLineair)
    {
        double encRev = convertUnitsToEncoder(360.0, Units::deg);
        int wrapAdd = std::abs((DPOS + static_cast<int>(encRev)) - EPOS);
        int wrapSub = std::abs((DPOS - static_cast<int>(encRev)) - EPOS);
        diff = std::min({ diff, wrapAdd, wrapSub });
    }

    int PTO2 = 10; 
    if (settings.find("PTO2") != settings.end())
    {
        PTO2 = std::stoi(settings.at("PTO2"));
    }
    else if (settings.find("PTOL") != settings.end())
    {
        PTO2 = std::stoi(settings.at("PTOL"));
    }
    bool positionReached = (diff <= PTO2);
    return positionReached;
}

bool Axis::timeOutReached(int start_time, int distance) {
    if (settings.find("SSPD") == settings.end()) return false;
    int speed = std::stoi(settings["SSPD"]);
    int est = (int)((distance / (double)speed) * 1000.0 * 1.25);
    if (settings.find("TOUT") != settings.end()) {
        int TOUT = std::stoi(settings["TOUT"]) * 3;
        if (TOUT > est) {
            est = TOUT;
        }
    }
    return ((getActualTime() - start_time) > est);
}
void Axis::receiveData(const std::string& data) {
    size_t eqPos = data.find('=');
    if (eqPos == std::string::npos) return;
    std::string tag = data.substr(0, eqPos);
    std::string val = data.substr(eqPos + 1);
    try {
        int ival = std::stoi(val);
        axis_data[tag] = ival;
        if (tag == "EPOS") {
            if (!previous_epos.empty()) {
                previous_epos = { previous_epos.back(), ival };
            }
            else {
                previous_epos.push_back(ival);
            }
            update_nb++;
        }
        else if (tag == "STAT") {
            if (isSafetyTimeoutTriggered()) {
                std::cerr << "Safety timeout triggered(TOU2). Consider RSET=0 or ENBL=1.\n";
            }
            if (isPositionFailTriggered()) {
                std::cerr << "Position fail(TOU3) triggered.\n";
            }
            if ((isThermalProtection1() || isThermalProtection2() || isErrorLimit() || isSafetyTimeoutTriggered())
                && AUTO_SEND_ENBL && xeryon_object && xeryon_object->ser)
            {
                xeryon_object->setMasterSetting("ENBL", "1");
                std::cout << "Auto-sent ENBL=1\n";
            }
        }
        if (isLogging) {
            if (logs.find(tag) == logs.end()) {
                logs[tag] = std::vector<int>();
            }
            logs[tag].push_back(ival);
        }
    }
    catch (...) {

    }
}
int Axis::getData(const std::string& TAG) {
    auto it = axis_data.find(TAG);
    if (it == axis_data.end()) return 0;
    return it->second;
}
std::string Axis::getStatBitAtIndex(int bit_index, const std::string& external_stat) {
    std::string st = external_stat.empty() ? std::to_string(axis_data["STAT"]) : external_stat;
    if (st.empty()) return "0";
    try {
        int val = std::stoi(st);
        std::bitset<32> b((unsigned long long)val);
        return b.test(bit_index) ? "1" : "0";
    }
    catch (...) {
        return "0";
    }
}
int Axis::massToCFREQ(int mass) {
    if (mass <= 50)   return 100000;
    if (mass <= 100)  return 60000;
    if (mass <= 250)  return 30000;
    if (mass <= 500)  return 10000;
    if (mass <= 1000) return 5000;
    return 3000;
}
std::string Axis::applySettingMultipliers(const std::string& tag, const std::string& value) {
    std::string adjVal = value;
    {
        size_t start = adjVal.find_first_not_of(" \t\r\n");
        if (start == std::string::npos) return value;
        size_t end = adjVal.find_last_not_of(" \t\r\n");
        adjVal = adjVal.substr(start, end - start + 1);
    }
    try {
        double dVal = std::stod(adjVal);
        if (tag.find("MAMP") != std::string::npos || tag.find("MIMP") != std::string::npos
            || tag.find("OFSA") != std::string::npos || tag.find("OFSB") != std::string::npos
            || tag.find("AMPL") != std::string::npos || tag.find("MAM2") != std::string::npos)
        {
            dVal = dVal * stage.amplitudeMultiplier;
            return std::to_string((int)dVal);
        }
        else if (tag.find("PHAC") != std::string::npos || tag.find("PHAS") != std::string::npos) {
            dVal = dVal * stage.phaseMultiplier;
            return std::to_string((int)dVal);
        }
        else if (tag.find("SSPD") != std::string::npos || tag.find("MSPD") != std::string::npos
            || tag.find("ISPD") != std::string::npos)
        {
            dVal = dVal * stage.speedMultiplier;
            return std::to_string((int)dVal);
        }
        else if (tag.find("LLIM") != std::string::npos || tag.find("RLIM") != std::string::npos
            || tag.find("HLIM") != std::string::npos)
        {
            if (stage.isLineair) {
                int epos = (int)convertUnitsToEncoder(dVal, Units::mm);
                return std::to_string(epos);
            }
            else {
                int epos = (int)convertUnitsToEncoder(dVal, Units::deg);
                return std::to_string(epos);
            }
        }
        else if (tag.find("POLI") != std::string::npos) {
            def_poli_value = adjVal;
        }
        else if (tag.find("MASS") != std::string::npos) {
            int m = (int)dVal;
            return std::to_string(massToCFREQ(m));
        }
    }
    catch (...) {
    }
    return adjVal;
}
void Axis::sendSettings() {
    sendCommandInternal(stage.encoderResolutionCommand);
    for (auto& kv : settings) {
        sendCommandInternal(kv.first + "=" + kv.second);
    }
}
void Axis::saveSettings() {
    sendCommandInternal("SAVE=0");
}
