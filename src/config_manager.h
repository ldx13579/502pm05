#ifndef CONFIG_MANAGER_H
#define CONFIG_MANAGER_H

#include <Arduino.h>
#include <SPI.h>
#include <SD.h>
#include "config.h"

// 前向声明
class RTCManager;
class WiFiManager;

class ConfigManager {
public:
    ConfigManager();
    ~ConfigManager();
    
    bool begin(RTCManager* rtcManager = NULL);
    
    bool loadConfigFromSD();
    bool saveConfigToSD();
    
    bool loadUsageFromSD();
    bool saveUsageToSD();
    
    void loadDefaultSupplies();
    void loadDefaultCards();
    
    bool addSupply(const SupplyInfo_t& supply);
    bool updateSupply(int index, const SupplyInfo_t& supply);
    bool removeSupply(int index);
    bool enableSupply(int index, bool enabled);
    
    int getEnabledSupplyCount();
    bool hasAnyEnabledSupply();
    int getFirstEnabledSupplyIndex();
    int getNextEnabledSupplyIndex(int currentIndex, int direction);
    
    bool addAdminCard(const AdminCard_t& card);
    bool updateAdminCard(int index, const AdminCard_t& card);
    bool removeAdminCard(int index);
    int findCardByUID(const byte* uid);
    
    void updateUsage(byte supplyType, float weightTaken);
    bool checkLowStock(byte supplyType);
    bool checkReorderNeeded(byte supplyType);
    float getCurrentStock(byte supplyType);
    float getMaxTakeWeight(byte supplyType);
    float getAnomalyThreshold(byte supplyType);
    
    bool isCardValid(const AdminCard_t& card);
    bool isCardExpired(const AdminCard_t& card);
    bool isCardActivated(const AdminCard_t& card);
    bool canUnlockSystem(const AdminCard_t& card);
    bool canUnlockSystemByUID(const byte* uid);
    
    void getCurrentDateTime(DateTime_t& dt);
    void setDateTime(const DateTime_t& dt);
    
    void setRTCManager(RTCManager* rtcManager);
    void setWiFiManager(WiFiManager* wifiManager);
    bool trySyncTimeFromNTP();
    
    int daysBetween(const DateTime_t& date1, const DateTime_t& date2);
    bool isDateAfter(const DateTime_t& checkDate, const DateTime_t& reference);
    bool isDateBefore(const DateTime_t& checkDate, const DateTime_t& reference);
    
private:
    unsigned long epochBase;
    DateTime_t systemBaseTime;
    RTCManager* rtcManager;
    WiFiManager* wifiManager;
    
    void serializeSupply(const SupplyInfo_t& supply, String& output);
    bool deserializeSupply(const String& line, SupplyInfo_t& supply);
    
    void serializeCard(const AdminCard_t& card, String& output);
    bool deserializeCard(const String& line, AdminCard_t& card);
    
    void serializeUsage(const UsageRecord_t& usage, String& output);
    bool deserializeUsage(const String& line, UsageRecord_t& usage);
    
    void serializeDateTime(const DateTime_t& dt, String& output);
    bool deserializeDateTime(const String& str, DateTime_t& dt);
    
    bool saveSection(const char* fileName, const char* sectionHeader);
    bool ensureConfigFiles();
};

#endif // CONFIG_MANAGER_H
