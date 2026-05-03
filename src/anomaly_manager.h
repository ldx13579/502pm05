#ifndef ANOMALY_MANAGER_H
#define ANOMALY_MANAGER_H

#include <Arduino.h>
#include "config.h"

// 前向声明
class ConfigManager;
class WiFiManager;
class BuzzerManager;

typedef enum {
    ANOMALY_NONE = 0,
    ANOMALY_FAST_OPERATIONS,
    ANOMALY_EXCESSIVE_WEIGHT,
    ANOMALY_MULTI_USER_RUSH
} AnomalyType_t;

typedef struct {
    bool isLocked;
    AnomalyType_t lockReason;
    unsigned long lockTime;
    char lockReasonText[50];
} LockStatus_t;

class AnomalyManager {
public:
    AnomalyManager();
    ~AnomalyManager();
    
    bool begin();
    
    void setConfigManager(ConfigManager* configMgr);
    void setWiFiManager(WiFiManager* wifiMgr);
    void setBuzzerManager(BuzzerManager* buzzerMgr);
    
    void recordOperation(const byte* adminId, byte supplyType, float weightTaken);
    
    bool checkForAnomaly(const byte* adminId, float weightTaken, AnomalyType_t& outType);
    
    bool checkFastOperations();
    bool checkExcessiveWeight(float weightTaken);
    bool checkMultiUserRush();
    
    void lockSystem(AnomalyType_t reason);
    bool tryUnlock();
    bool isSystemLocked();
    const LockStatus_t& getLockStatus();
    
    bool sendAnomalyAlert(AnomalyType_t type);
    
    void update();
    void clearOperationHistory();
    
    float getAverageWeightForSupply(byte supplyType);
    
private:
    OperationRecord_t operationHistory[ANOMALY_MAX_OPERATIONS];
    int operationCount;
    LockStatus_t lockStatus;
    ConfigManager* configManager;
    WiFiManager* wifiManager;
    BuzzerManager* buzzerManager;
    
    int getRecentOperationsInWindow(unsigned long windowMs);
    int countUniqueUsersInRecentOperations();
    const char* getAnomalyText(AnomalyType_t type);
};

#endif // ANOMALY_MANAGER_H
