#include "anomaly_manager.h"
#include "config_manager.h"
#include "wifi_manager.h"
#include "buzzer_manager.h"

AnomalyManager::AnomalyManager() {
    operationCount = 0;
    configManager = NULL;
    wifiManager = NULL;
    buzzerManager = NULL;
    
    memset(&lockStatus, 0, sizeof(lockStatus));
    lockStatus.isLocked = false;
    lockStatus.lockReason = ANOMALY_NONE;
}

AnomalyManager::~AnomalyManager() {
}

bool AnomalyManager::begin() {
    memset(operationHistory, 0, sizeof(operationHistory));
    operationCount = 0;
    memset(&lockStatus, 0, sizeof(lockStatus));
    lockStatus.isLocked = false;
    
    Serial.println(F("AnomalyManager initialized"));
    return true;
}

void AnomalyManager::setConfigManager(ConfigManager* configMgr) {
    configManager = configMgr;
}

void AnomalyManager::setWiFiManager(WiFiManager* wifiMgr) {
    wifiManager = wifiMgr;
}

void AnomalyManager::setBuzzerManager(BuzzerManager* buzzerMgr) {
    buzzerManager = buzzerMgr;
}

void AnomalyManager::recordOperation(const byte* adminId, byte supplyType, float weightTaken) {
    if (operationCount >= ANOMALY_MAX_OPERATIONS) {
        for (int i = 0; i < operationCount - 1; i++) {
            operationHistory[i] = operationHistory[i + 1];
        }
        operationCount--;
    }
    
    OperationRecord_t& record = operationHistory[operationCount];
    memcpy(record.adminId, adminId, 4);
    record.supplyType = supplyType;
    record.weightTaken = weightTaken;
    record.timestamp = millis();
    record.isAnomalous = false;
    
    operationCount++;
    
    Serial.print(F("Operation recorded: supply="));
    Serial.print(supplyType);
    Serial.print(F(", weight="));
    Serial.println(weightTaken);
}

int AnomalyManager::getRecentOperationsInWindow(unsigned long windowMs) {
    unsigned long now = millis();
    int count = 0;
    
    for (int i = 0; i < operationCount; i++) {
        if (now - operationHistory[i].timestamp <= windowMs) {
            count++;
        }
    }
    
    return count;
}

int AnomalyManager::countUniqueUsersInRecentOperations() {
    if (operationCount == 0) return 0;
    
    byte uniqueUsers[4][4];
    int uniqueCount = 0;
    unsigned long now = millis();
    
    for (int i = 0; i < operationCount; i++) {
        if (now - operationHistory[i].timestamp > ANOMALY_TIME_WINDOW_MS) {
            continue;
        }
        
        bool found = false;
        for (int j = 0; j < uniqueCount; j++) {
            if (memcmp(operationHistory[i].adminId, uniqueUsers[j], 4) == 0) {
                found = true;
                break;
            }
        }
        
        if (!found && uniqueCount < 4) {
            memcpy(uniqueUsers[uniqueCount], operationHistory[i].adminId, 4);
            uniqueCount++;
        }
    }
    
    return uniqueCount;
}

bool AnomalyManager::checkFastOperations() {
    int recentOps = getRecentOperationsInWindow(ANOMALY_TIME_WINDOW_MS);
    return recentOps >= ANOMALY_MAX_OPERATIONS;
}

float AnomalyManager::getAverageWeightForSupply(byte supplyType) {
    float totalWeight = 0;
    int count = 0;
    
    for (int i = 0; i < operationCount; i++) {
        if (operationHistory[i].supplyType == supplyType && !operationHistory[i].isAnomalous) {
            totalWeight += operationHistory[i].weightTaken;
            count++;
        }
    }
    
    if (count == 0) {
        return 0;
    }
    
    return totalWeight / count;
}

bool AnomalyManager::checkExcessiveWeight(float weightTaken) {
    byte supplyType = operationHistory[operationCount - 1].supplyType;
    
    float maxTakeWeight = 500.0f;
    float anomalyThreshold = 3.0f;
    
    if (configManager != NULL) {
        maxTakeWeight = configManager->getMaxTakeWeight(supplyType);
        anomalyThreshold = configManager->getAnomalyThreshold(supplyType);
    }
    
    if (maxTakeWeight > 0 && weightTaken > maxTakeWeight) {
        Serial.print(F("Exceeds max take weight: "));
        Serial.print(weightTaken);
        Serial.print(F("g > "));
        Serial.print(maxTakeWeight);
        Serial.println(F("g"));
        return true;
    }
    
    if (weightTaken < ANOMALY_MIN_WEIGHT_G) {
        return false;
    }
    
    float avgWeight = getAverageWeightForSupply(supplyType);
    
    if (avgWeight == 0) {
        avgWeight = 100.0f;
    }
    
    float threshold = avgWeight * anomalyThreshold;
    
    Serial.print(F("Weight check: taken="));
    Serial.print(weightTaken);
    Serial.print(F(", avg="));
    Serial.print(avgWeight);
    Serial.print(F(", threshold="));
    Serial.print(threshold);
    Serial.print(F(", maxTake="));
    Serial.println(maxTakeWeight);
    
    return weightTaken > threshold;
}

bool AnomalyManager::checkMultiUserRush() {
    int uniqueUsers = countUniqueUsersInRecentOperations();
    int recentOps = getRecentOperationsInWindow(ANOMALY_TIME_WINDOW_MS);
    
    return (uniqueUsers >= 2) && (recentOps >= 2);
}

bool AnomalyManager::checkForAnomaly(const byte* adminId, float weightTaken, AnomalyType_t& outType) {
    outType = ANOMALY_NONE;
    
    if (operationCount == 0) {
        return false;
    }
    
    if (checkMultiUserRush()) {
        outType = ANOMALY_MULTI_USER_RUSH;
        return true;
    }
    
    if (checkFastOperations()) {
        outType = ANOMALY_FAST_OPERATIONS;
        return true;
    }
    
    if (checkExcessiveWeight(weightTaken)) {
        outType = ANOMALY_EXCESSIVE_WEIGHT;
        return true;
    }
    
    return false;
}

const char* AnomalyManager::getAnomalyText(AnomalyType_t type) {
    switch (type) {
        case ANOMALY_FAST_OPERATIONS:
            return "Fast Ops Detected";
        case ANOMALY_EXCESSIVE_WEIGHT:
            return "Excessive Weight";
        case ANOMALY_MULTI_USER_RUSH:
            return "Multi-User Rush";
        default:
            return "Unknown";
    }
}

void AnomalyManager::lockSystem(AnomalyType_t reason) {
    lockStatus.isLocked = true;
    lockStatus.lockReason = reason;
    lockStatus.lockTime = millis();
    strncpy(lockStatus.lockReasonText, getAnomalyText(reason), 49);
    lockStatus.lockReasonText[49] = '\0';
    
    Serial.print(F("SYSTEM LOCKED! Reason: "));
    Serial.println(lockStatus.lockReasonText);
    
    if (buzzerManager != NULL) {
        buzzerManager->playSound(BUZZER_SOUND_LOCKED);
        delay(500);
        buzzerManager->setAlarmActive(true);
    }
    
    sendAnomalyAlert(reason);
}

bool AnomalyManager::tryUnlock() {
    if (!lockStatus.isLocked) {
        return true;
    }
    
    lockStatus.isLocked = false;
    lockStatus.lockReason = ANOMALY_NONE;
    strncpy(lockStatus.lockReasonText, "Unlocked", 49);
    
    if (buzzerManager != NULL) {
        buzzerManager->stopAll();
        buzzerManager->playSound(BUZZER_SOUND_SUCCESS);
    }
    
    Serial.println(F("System UNLOCKED by admin"));
    
    return true;
}

bool AnomalyManager::isSystemLocked() {
    return lockStatus.isLocked;
}

const LockStatus_t& AnomalyManager::getLockStatus() {
    return lockStatus;
}

bool AnomalyManager::sendAnomalyAlert(AnomalyType_t type) {
    if (wifiManager == NULL || !wifiManager->isConnected()) {
        Serial.println(F("WiFi not connected, cannot send alert"));
        return false;
    }
    
    String jsonBody;
    jsonBody = "{";
    jsonBody += "\"alert_type\":";
    jsonBody += String(ALERT_TYPE_ANOMALY);
    jsonBody += ",\"reason\":\"";
    jsonBody += getAnomalyText(type);
    jsonBody += "\",\"timestamp\":\"";
    
    if (configManager != NULL) {
        DateTime_t dt;
        configManager->getCurrentDateTime(dt);
        char timeStr[32];
        snprintf(timeStr, sizeof(timeStr), "%04d-%02d-%02d %02d:%02d:%02d",
                 dt.year, dt.month, dt.day, dt.hour, dt.minute, dt.second);
        jsonBody += timeStr;
    } else {
        jsonBody += "unknown";
    }
    
    jsonBody += "\"}";
    
    Serial.print(F("Sending anomaly alert: "));
    Serial.println(jsonBody);
    
    bool result = wifiManager->httpPost(SERVER_HOST, SERVER_PORT, ALERT_API_PATH,
                                         "application/json", jsonBody.c_str());
    
    if (result) {
        Serial.println(F("Anomaly alert sent successfully"));
    } else {
        Serial.println(F("Failed to send anomaly alert"));
    }
    
    return result;
}

void AnomalyManager::update() {
    if (buzzerManager != NULL) {
        buzzerManager->update();
    }
}

void AnomalyManager::clearOperationHistory() {
    memset(operationHistory, 0, sizeof(operationHistory));
    operationCount = 0;
    Serial.println(F("Operation history cleared"));
}
