#ifndef XERYON_H
#define XERYON_H

#include <string>
#include <map>
#include <vector>
#include <thread>
#include <chrono>
#include <bitset>
#include <stdexcept>
#include <iostream>

// Platform-specific types
#ifdef _WIN32
    #include <windows.h>
    typedef HANDLE SerialHandle;
#else
    typedef void* SerialHandle;
#endif

#define DEBUG_MODE false
#define OUTPUT_TO_CONSOLE true
#define DISABLE_WAITING false
#define AUTO_SEND_SETTINGS true
#define AUTO_SEND_ENBL true

const std::string SETTINGS_FILENAME = "C:/Users/settings_default.txt"; //ADJUST ME
static const std::string LIBRARY_VERSION = "v1.88";

static const double AMPLITUDE_MULTIPLIER = 1456.0;
static const double PHASE_MULTIPLIER = 182.0;
static const int    DEFAULT_POLI_VALUE = 200;

#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif

static const std::vector<std::string> NOT_SETTING_COMMANDS = {
    "DPOS","EPOS","HOME","ZERO","RSET","INDX","STEP","MOVE","STOP","CONT",
    "SAVE","STAT","TIME","SRNO","SOFT","XLA3","XLA1","XRT1","XRT3","XLS1",
    "XLS3","SFRQ","SYNC"
};

enum class Units {
    mm,
    mu,
    nm,
    inch,
    minch,
    enc,
    rad,
    mrad,
    deg
};

std::string unitToString(Units unit);

class Stage {
public:
    bool        isLineair;
    std::string encoderResolutionCommand;
    double      encoderResolution;
    int         speedMultiplier;
    double      amplitudeMultiplier;
    double      phaseMultiplier;

    Stage(bool isLineair,
        std::string encoderResCmd,
        double encoderRes,
        int speedMult);
};

class Axis;

class Serial {
public:
    Serial(const std::string& port, int baudrate);
    virtual ~Serial();
    virtual bool isOpen() const;
    virtual void write(const std::string& data);
    virtual std::string readline();
    virtual void flush();
    virtual void close();
protected:
    SerialHandle hSerial;
    void open(const std::string& port, int baudrate);
};

class Xeryon {
public:
    Xeryon(const std::string& COM_port = "", int baudrate = 115200);
    ~Xeryon();

    bool isSingleAxisSystem();
    void start(bool external_communication_thread = false,
        const std::string& external_settings_default = "");
    void stop();
    void stopMovements();
    void reset();
    Axis* addAxis(Stage stage, char axis_letter);
    Axis* addAxis(const std::string& productName, char axis_letter);
    std::vector<Axis*> getAllAxis();
    void readSettings(const std::string& external_settings_default = "");
    void setMasterSetting(const std::string& tag,
        const std::string& value,
        bool fromSettingsFile = false);
    void sendMasterSettings(bool axis = false);
    void saveMasterSettings(bool axis = false);
    void setCOMPort(const std::string& com_port);
    Axis* getAxis(char letter);
    void processData();

public:
    Serial* ser;
    std::string COM_port;
    int baudrate;
    bool stop_thread;
    std::thread* thread;
    std::map<std::string, std::string> master_settings;
    std::vector<Axis*> axis_list;
    std::vector<char>   axis_letter_list;
};

class Axis {
public:
    Axis(Xeryon* xeryon_object, char axis_letter, Stage stage);

    bool findIndex(bool forceWaiting = true, int direction = 0);
    void move(int value);
    bool setDPOS(double value,
        Units differentUnits = Units::mm,
        bool outputToConsole = true,
        bool forceWaiting = true);
    void setTRGS(double value);
    void setTRGW(double value);
    void setTRGP(double value);
    void setTRGN(int value);
    double getDPOS();
    Units  getUnit();
    void   step(double value, bool forceWaiting = true);
    double getEPOS();
    void   setUnits(Units units);
    void   startLogging(bool increase_poli = true);
    std::map<std::string, std::vector<int>> endLogging(bool convertTimeAndEpos = false);
    int getFrequency();
    void setSetting(const std::string& tag,
        const std::string& value,
        bool fromSettingsFile = false,
        bool doNotSendThrough = false);
    void startScan(int direction, double execTime = 0, bool untilLimit = false);
    void stopScan();
    void setSpeed(double speed);
    double userLinearSpeedToMmPerSec(double speed) const;
    double userRotationalSpeedToDegPerSec(double speed) const;
    std::string getSetting(const std::string& tag);
    void setPTOL(int value);
    void setPTO2(int value);
    void sendCommand(const std::string& command);
    void reset();
    bool isThermalProtection1(const std::string& external_stat = "");
    bool isThermalProtection2(const std::string& external_stat = "");
    bool isForceZero(const std::string& external_stat = "");
    bool isMotorOn(const std::string& external_stat = "");
    bool isClosedLoop(const std::string& external_stat = "");
    bool isEncoderAtIndex(const std::string& external_stat = "");
    bool isEncoderValid(const std::string& external_stat = "");
    bool isSearchingIndex(const std::string& external_stat = "");
    bool isPositionReached(const std::string& external_stat = "");
    bool isEncoderError(const std::string& external_stat = "");
    bool isScanning(const std::string& external_stat = "");
    bool isAtLeftEnd(const std::string& external_stat = "");
    bool isAtRightEnd(const std::string& external_stat = "");
    bool isErrorLimit(const std::string& external_stat = "");
    bool isSearchingOptimalFrequency(const std::string& external_stat = "");
    bool isSafetyTimeoutTriggered(const std::string& external_stat = "");
    bool isPositionFailTriggered(const std::string& external_stat = "");
    char getLetter();
    std::string applySettingMultipliers(const std::string& tag,
        const std::string& value);
    void sendSettings();
    void saveSettings();
    double convertUnitsToEncoder(double value, Units units = Units::mm);
    double convertEncoderUnitsToUnits(double value, Units units = Units::mm);
    void sendCommandInternal(const std::string& command);
    void waitForUpdate();
    bool isWithinTol(int DPOS);
    bool timeOutReached(int start_time, int distance);
    void receiveData(const std::string& data);
    int  getData(const std::string& TAG);
    std::string getStatBitAtIndex(int bit_index,
        const std::string& external_stat = "");
    int massToCFREQ(int mass);
public:
    char       axis_letter;
    Xeryon* xeryon_object;
    std::map<std::string, int>    axis_data;
    std::map<std::string, std::string> settings;
    Stage      stage;
    Units      units;
    int        update_nb;
    bool       was_valid_DPOS;
    std::string def_poli_value;
    bool       isLogging;
    std::map<std::string, std::vector<int>> logs;
    std::vector<int> previous_epos;
    std::vector<int> previous_time;
};

inline int getActualTime() {
    return static_cast<int>(
        std::chrono::duration_cast<std::chrono::milliseconds>(
            std::chrono::system_clock::now().time_since_epoch()
        ).count()
        );
}

#endif 
