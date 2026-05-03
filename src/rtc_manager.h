#ifndef RTC_MANAGER_H
#define RTC_MANAGER_H

#include <Arduino.h>
#include <Wire.h>
#include "config.h"
#include "wifi_manager.h"

#define DS3231_ADDRESS  0x68
#define SECONDS_FROM_1970_TO_2000  946684800UL
#define NTP_PACKET_SIZE 48
#define NTP_SERVER "pool.ntp.org"
#define NTP_PORT 123
#define NTP_TIMEOUT 5000

class RTCManager {
public:
    RTCManager();
    ~RTCManager();
    
    bool begin();
    
    bool isRTCExists();
    bool readTime(DateTime_t& dt);
    bool writeTime(const DateTime_t& dt);
    
    bool syncTimeFromNTP(WiFiManager& wifiManager);
    bool syncTimeFromNTPWithESP(WiFiManager& wifiManager);
    
    unsigned long getEpochTime();
    bool setEpochTime(unsigned long epoch);
    
    void convertEpochToDateTime(unsigned long epoch, DateTime_t& dt);
    unsigned long convertDateTimeToEpoch(const DateTime_t& dt);
    
    void adjustTime(long seconds);
    
    bool hasValidTime();
    void setTimeValid(bool valid);
    
private:
    bool rtcAvailable;
    bool timeValid;
    
    byte bcdToDec(byte val);
    byte decToBcd(byte val);
    
    byte readRTCByte(byte reg);
    bool writeRTCByte(byte reg, byte value);
    
    bool sendNTPSyncViaAT(WiFiManager& wifiManager);
};

#endif // RTC_MANAGER_H
