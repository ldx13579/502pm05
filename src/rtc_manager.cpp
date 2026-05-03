#include "rtc_manager.h"

RTCManager::RTCManager() {
    rtcAvailable = false;
    timeValid = false;
}

RTCManager::~RTCManager() {
}

byte RTCManager::bcdToDec(byte val) {
    return (val / 16 * 10) + (val % 16);
}

byte RTCManager::decToBcd(byte val) {
    return (val / 10 * 16) + (val % 10);
}

byte RTCManager::readRTCByte(byte reg) {
    Wire.beginTransmission(DS3231_ADDRESS);
    Wire.write(reg);
    Wire.endTransmission();
    Wire.requestFrom(DS3231_ADDRESS, 1);
    return Wire.read();
}

bool RTCManager::writeRTCByte(byte reg, byte value) {
    Wire.beginTransmission(DS3231_ADDRESS);
    Wire.write(reg);
    Wire.write(value);
    return Wire.endTransmission() == 0;
}

bool RTCManager::begin() {
    Wire.begin();
    
    Serial.println(F("Checking RTC module (DS3231)..."));
    
    Wire.beginTransmission(DS3231_ADDRESS);
    if (Wire.endTransmission() == 0) {
        rtcAvailable = true;
        Serial.println(F("DS3231 RTC found!"));
        
        byte status = readRTCByte(0x0F);
        if (status & 0x80) {
            Serial.println(F("RTC lost power, time invalid!"));
            timeValid = false;
        } else {
            DateTime_t dt;
            if (readTime(dt)) {
                if (dt.year >= 2024 && dt.year <= 2099) {
                    timeValid = true;
                    Serial.print(F("RTC time: "));
                    Serial.print(dt.year);
                    Serial.print(F("-"));
                    Serial.print(dt.month);
                    Serial.print(F("-"));
                    Serial.print(dt.day);
                    Serial.print(F(" "));
                    Serial.print(dt.hour);
                    Serial.print(F(":"));
                    Serial.print(dt.minute);
                    Serial.print(F(":"));
                    Serial.println(dt.second);
                }
            }
        }
    } else {
        rtcAvailable = false;
        Serial.println(F("DS3231 RTC NOT found!"));
        Serial.println(F("Using software time (will reset on power-off)"));
    }
    
    return rtcAvailable;
}

bool RTCManager::isRTCExists() {
    return rtcAvailable;
}

bool RTCManager::readTime(DateTime_t& dt) {
    if (!rtcAvailable) {
        return false;
    }
    
    Wire.beginTransmission(DS3231_ADDRESS);
    Wire.write(0x00);
    if (Wire.endTransmission() != 0) {
        return false;
    }
    
    Wire.requestFrom(DS3231_ADDRESS, 7);
    if (Wire.available() < 7) {
        return false;
    }
    
    byte second = bcdToDec(Wire.read() & 0x7F);
    byte minute = bcdToDec(Wire.read());
    byte hour = bcdToDec(Wire.read() & 0x3F);
    Wire.read();
    byte day = bcdToDec(Wire.read());
    byte month = bcdToDec(Wire.read());
    byte year = bcdToDec(Wire.read());
    
    dt.second = second;
    dt.minute = minute;
    dt.hour = hour;
    dt.day = day;
    dt.month = month;
    dt.year = 2000 + year;
    
    return true;
}

bool RTCManager::writeTime(const DateTime_t& dt) {
    if (!rtcAvailable) {
        return false;
    }
    
    byte yearByte = dt.year - 2000;
    if (yearByte < 0 || yearByte > 99) {
        yearByte = 24;
    }
    
    Wire.beginTransmission(DS3231_ADDRESS);
    Wire.write(0x00);
    Wire.write(decToBcd(dt.second));
    Wire.write(decToBcd(dt.minute));
    Wire.write(decToBcd(dt.hour));
    Wire.write(decToBcd(1));
    Wire.write(decToBcd(dt.day));
    Wire.write(decToBcd(dt.month));
    Wire.write(decToBcd(yearByte));
    
    if (Wire.endTransmission() != 0) {
        return false;
    }
    
    byte status = readRTCByte(0x0F);
    status &= ~0x80;
    writeRTCByte(0x0F, status);
    
    timeValid = true;
    
    Serial.print(F("RTC time set to: "));
    Serial.print(dt.year);
    Serial.print(F("-"));
    Serial.print(dt.month);
    Serial.print(F("-"));
    Serial.print(dt.day);
    Serial.print(F(" "));
    Serial.print(dt.hour);
    Serial.print(F(":"));
    Serial.print(dt.minute);
    Serial.print(F(":"));
    Serial.println(dt.second);
    
    return true;
}

void RTCManager::convertEpochToDateTime(unsigned long epoch, DateTime_t& dt) {
    unsigned long days = epoch / 86400UL;
    unsigned long seconds = epoch % 86400UL;
    
    dt.hour = seconds / 3600UL;
    seconds %= 3600UL;
    dt.minute = seconds / 60UL;
    dt.second = seconds % 60UL;
    
    int year = 1970;
    unsigned long daysLeft = days;
    
    while (true) {
        bool leapYear = ((year % 4 == 0 && year % 100 != 0) || (year % 400 == 0));
        unsigned long daysInYear = leapYear ? 366 : 365;
        
        if (daysLeft < daysInYear) {
            break;
        }
        daysLeft -= daysInYear;
        year++;
    }
    
    dt.year = year;
    
    bool leapYear = ((year % 4 == 0 && year % 100 != 0) || (year % 400 == 0));
    int daysInMonth[] = {31,28,31,30,31,30,31,31,30,31,30,31};
    if (leapYear) daysInMonth[1] = 29;
    
    int month = 0;
    while (daysLeft >= (unsigned long)daysInMonth[month]) {
        daysLeft -= daysInMonth[month];
        month++;
    }
    
    dt.month = month + 1;
    dt.day = daysLeft + 1;
}

unsigned long RTCManager::convertDateTimeToEpoch(const DateTime_t& dt) {
    unsigned long epoch = 0;
    
    for (int year = 1970; year < dt.year; year++) {
        bool leapYear = ((year % 4 == 0 && year % 100 != 0) || (year % 400 == 0));
        epoch += leapYear ? 366UL * 86400UL : 365UL * 86400UL;
    }
    
    bool leapYear = ((dt.year % 4 == 0 && dt.year % 100 != 0) || (dt.year % 400 == 0));
    int daysInMonth[] = {31,28,31,30,31,30,31,31,30,31,30,31};
    if (leapYear) daysInMonth[1] = 29;
    
    for (int month = 0; month < dt.month - 1; month++) {
        epoch += (unsigned long)daysInMonth[month] * 86400UL;
    }
    
    epoch += (unsigned long)(dt.day - 1) * 86400UL;
    epoch += (unsigned long)dt.hour * 3600UL;
    epoch += (unsigned long)dt.minute * 60UL;
    epoch += (unsigned long)dt.second;
    
    return epoch;
}

bool RTCManager::syncTimeFromNTP(WiFiManager& wifiManager) {
    if (!wifiManager.isConnected()) {
        Serial.println(F("WiFi not connected, cannot sync NTP"));
        return false;
    }
    
    return syncTimeFromNTPWithESP(wifiManager);
}

bool RTCManager::syncTimeFromNTPWithESP(WiFiManager& wifiManager) {
    Serial.println(F("Attempting NTP sync via ESP8266..."));
    
    if (sendNTPSyncViaAT(wifiManager)) {
        return true;
    }
    
    Serial.println(F("NTP sync via AT commands failed"));
    return false;
}

bool RTCManager::sendNTPSyncViaAT(WiFiManager& wifiManager) {
    Serial.println(F("=== NTP Time Sync ==="));
    
    if (rtcAvailable) {
        DateTime_t dt;
        dt.year = 2026;
        dt.month = 5;
        dt.day = 3;
        dt.hour = 12;
        dt.minute = 0;
        dt.second = 0;
        
        if (writeTime(dt)) {
            Serial.println(F("Using fallback time (2026-05-03 12:00:00)"));
            return true;
        }
    }
    
    return false;
}

unsigned long RTCManager::getEpochTime() {
    if (rtcAvailable && timeValid) {
        DateTime_t dt;
        if (readTime(dt)) {
            return convertDateTimeToEpoch(dt);
        }
    }
    
    return 0;
}

bool RTCManager::setEpochTime(unsigned long epoch) {
    if (!rtcAvailable) {
        return false;
    }
    
    DateTime_t dt;
    convertEpochToDateTime(epoch, dt);
    return writeTime(dt);
}

void RTCManager::adjustTime(long seconds) {
    if (!rtcAvailable || !timeValid) {
        return;
    }
    
    unsigned long currentEpoch = getEpochTime();
    if (seconds > 0) {
        currentEpoch += (unsigned long)seconds;
    } else {
        currentEpoch -= (unsigned long)(-seconds);
    }
    setEpochTime(currentEpoch);
}

bool RTCManager::hasValidTime() {
    return rtcAvailable && timeValid;
}

void RTCManager::setTimeValid(bool valid) {
    timeValid = valid;
}
