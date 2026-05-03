#include "config_manager.h"
#include "rtc_manager.h"
#include "wifi_manager.h"

ConfigManager::ConfigManager() {
    epochBase = 0;
    systemBaseTime = {2026, 5, 2, 0, 0, 0};
    rtcManager = NULL;
    wifiManager = NULL;
}

ConfigManager::~ConfigManager() {
}

bool ConfigManager::begin(RTCManager* rtcMgr) {
    Serial.println(F("ConfigManager initializing..."));
    
    rtcManager = rtcMgr;
    
    loadDefaultSupplies();
    loadDefaultCards();
    
    memset(g_usageRecords, 0, sizeof(g_usageRecords));
    for (int i = 0; i < g_supplyCount; i++) {
        g_usageRecords[i].supplyType = g_supplies[i].type;
        g_usageRecords[i].totalTaken = 0;
        g_usageRecords[i].lastCheckWeight = g_supplies[i].currentStock;
        g_usageRecords[i].lastUpdated = millis();
    }
    
    Serial.println(F("ConfigManager initialized"));
    return true;
}

void ConfigManager::setRTCManager(RTCManager* rtcMgr) {
    rtcManager = rtcMgr;
}

void ConfigManager::setWiFiManager(WiFiManager* wifiMgr) {
    wifiManager = wifiMgr;
}

bool ConfigManager::trySyncTimeFromNTP() {
    if (wifiManager == NULL || rtcManager == NULL) {
        return false;
    }
    
    return rtcManager->syncTimeFromNTP(*wifiManager);
}

void ConfigManager::loadDefaultSupplies() {
    g_supplyCount = DEFAULT_SUPPLY_COUNT;
    for (int i = 0; i < DEFAULT_SUPPLY_COUNT && i < MAX_SUPPLIES_COUNT; i++) {
        g_supplies[i] = g_defaultSupplies[i];
    }
    Serial.print(F("Loaded default supplies: "));
    Serial.println(g_supplyCount);
}

void ConfigManager::loadDefaultCards() {
    g_adminCardCount = DEFAULT_CARD_COUNT;
    for (int i = 0; i < DEFAULT_CARD_COUNT && i < MAX_ADMIN_COUNT; i++) {
        g_adminCards[i] = g_defaultCards[i];
    }
    Serial.print(F("Loaded default cards: "));
    Serial.println(g_adminCardCount);
}

void ConfigManager::serializeSupply(const SupplyInfo_t& supply, String& output) {
    char buffer[160];
    snprintf(buffer, sizeof(buffer), "SUPPLY,%d,%s,%.2f,%.2f,%.2f,%.2f,%d,%.2f,%.2f",
             supply.type,
             supply.name,
             supply.unitWeight,
             supply.lowThreshold,
             supply.currentStock,
             supply.reorderThreshold,
             supply.enabled ? 1 : 0,
             supply.maxTakeWeight,
             supply.anomalyThreshold);
    output = buffer;
}

bool ConfigManager::deserializeSupply(const String& line, SupplyInfo_t& supply) {
    if (!line.startsWith("SUPPLY,")) return false;
    
    int pos = 7;
    int nextPos;
    
    nextPos = line.indexOf(',', pos);
    if (nextPos == -1) return false;
    supply.type = (byte)line.substring(pos, nextPos).toInt();
    pos = nextPos + 1;
    
    nextPos = line.indexOf(',', pos);
    if (nextPos == -1) return false;
    String name = line.substring(pos, nextPos);
    name.toCharArray(supply.name, MAX_NAME_LENGTH);
    pos = nextPos + 1;
    
    nextPos = line.indexOf(',', pos);
    if (nextPos == -1) return false;
    supply.unitWeight = line.substring(pos, nextPos).toFloat();
    pos = nextPos + 1;
    
    nextPos = line.indexOf(',', pos);
    if (nextPos == -1) return false;
    supply.lowThreshold = line.substring(pos, nextPos).toFloat();
    pos = nextPos + 1;
    
    nextPos = line.indexOf(',', pos);
    if (nextPos == -1) return false;
    supply.currentStock = line.substring(pos, nextPos).toFloat();
    pos = nextPos + 1;
    
    nextPos = line.indexOf(',', pos);
    if (nextPos == -1) return false;
    supply.reorderThreshold = line.substring(pos, nextPos).toFloat();
    pos = nextPos + 1;
    
    nextPos = line.indexOf(',', pos);
    if (nextPos == -1) {
        supply.enabled = (line.substring(pos).toInt() == 1);
        supply.maxTakeWeight = 100.0f;
        supply.anomalyThreshold = 3.0f;
        return true;
    }
    supply.enabled = (line.substring(pos, nextPos).toInt() == 1);
    pos = nextPos + 1;
    
    nextPos = line.indexOf(',', pos);
    if (nextPos == -1) {
        supply.maxTakeWeight = line.substring(pos).toFloat();
        supply.anomalyThreshold = 3.0f;
        return true;
    }
    supply.maxTakeWeight = line.substring(pos, nextPos).toFloat();
    pos = nextPos + 1;
    
    supply.anomalyThreshold = line.substring(pos).toFloat();
    if (supply.anomalyThreshold <= 0) supply.anomalyThreshold = 3.0f;
    
    return true;
}

void ConfigManager::serializeDateTime(const DateTime_t& dt, String& output) {
    char buffer[32];
    snprintf(buffer, sizeof(buffer), "%04d-%02d-%02d %02d:%02d:%02d",
             dt.year, dt.month, dt.day,
             dt.hour, dt.minute, dt.second);
    output = buffer;
}

bool ConfigManager::deserializeDateTime(const String& str, DateTime_t& dt) {
    if (str.length() < 19) return false;
    
    dt.year = str.substring(0, 4).toInt();
    dt.month = str.substring(5, 7).toInt();
    dt.day = str.substring(8, 10).toInt();
    dt.hour = str.substring(11, 13).toInt();
    dt.minute = str.substring(14, 16).toInt();
    dt.second = str.substring(17, 19).toInt();
    
    return true;
}

void ConfigManager::serializeCard(const AdminCard_t& card, String& output) {
    char uidStr[12];
    snprintf(uidStr, sizeof(uidStr), "%02X%02X%02X%02X",
             card.uid[0], card.uid[1], card.uid[2], card.uid[3]);
    
    String validFromStr, validUntilStr;
    serializeDateTime(card.validFrom, validFromStr);
    serializeDateTime(card.validUntil, validUntilStr);
    
    char buffer[256];
    snprintf(buffer, sizeof(buffer), "CARD,%s,%s,%d,%s,%s,%d,%d",
             uidStr,
             card.name,
             card.isActive ? 1 : 0,
             validFromStr.c_str(),
             validUntilStr.c_str(),
             card.isSuperAdmin ? 1 : 0,
             card.hasUnlockPermission ? 1 : 0);
    output = buffer;
}

bool ConfigManager::deserializeCard(const String& line, AdminCard_t& card) {
    if (!line.startsWith("CARD,")) return false;
    
    int pos = 5;
    int nextPos;
    
    nextPos = line.indexOf(',', pos);
    if (nextPos == -1) return false;
    String uidStr = line.substring(pos, nextPos);
    for (int i = 0; i < 4; i++) {
        String byteStr = uidStr.substring(i * 2, i * 2 + 2);
        card.uid[i] = (byte)strtol(byteStr.c_str(), NULL, 16);
    }
    pos = nextPos + 1;
    
    nextPos = line.indexOf(',', pos);
    if (nextPos == -1) return false;
    String name = line.substring(pos, nextPos);
    name.toCharArray(card.name, MAX_NAME_LENGTH);
    pos = nextPos + 1;
    
    nextPos = line.indexOf(',', pos);
    if (nextPos == -1) return false;
    card.isActive = (line.substring(pos, nextPos).toInt() == 1);
    pos = nextPos + 1;
    
    String dateStr = line.substring(pos, pos + 19);
    deserializeDateTime(dateStr, card.validFrom);
    pos += 20;
    
    nextPos = line.indexOf(',', pos);
    if (nextPos == -1) return false;
    dateStr = line.substring(pos, nextPos);
    deserializeDateTime(dateStr, card.validUntil);
    pos = nextPos + 1;
    
    nextPos = line.indexOf(',', pos);
    if (nextPos == -1) {
        card.isSuperAdmin = (line.substring(pos).toInt() == 1);
        card.hasUnlockPermission = card.isSuperAdmin;
        return true;
    }
    card.isSuperAdmin = (line.substring(pos, nextPos).toInt() == 1);
    pos = nextPos + 1;
    
    card.hasUnlockPermission = (line.substring(pos).toInt() == 1);
    
    if (card.isSuperAdmin && !card.hasUnlockPermission) {
        card.hasUnlockPermission = true;
    }
    
    return true;
}

void ConfigManager::serializeUsage(const UsageRecord_t& usage, String& output) {
    char buffer[64];
    snprintf(buffer, sizeof(buffer), "USAGE,%d,%.2f,%.2f,%lu",
             usage.supplyType,
             usage.totalTaken,
             usage.lastCheckWeight,
             usage.lastUpdated);
    output = buffer;
}

bool ConfigManager::deserializeUsage(const String& line, UsageRecord_t& usage) {
    if (!line.startsWith("USAGE,")) return false;
    
    int pos = 6;
    int nextPos;
    
    nextPos = line.indexOf(',', pos);
    if (nextPos == -1) return false;
    usage.supplyType = (byte)line.substring(pos, nextPos).toInt();
    pos = nextPos + 1;
    
    nextPos = line.indexOf(',', pos);
    if (nextPos == -1) return false;
    usage.totalTaken = line.substring(pos, nextPos).toFloat();
    pos = nextPos + 1;
    
    nextPos = line.indexOf(',', pos);
    if (nextPos == -1) return false;
    usage.lastCheckWeight = line.substring(pos, nextPos).toFloat();
    pos = nextPos + 1;
    
    usage.lastUpdated = strtoul(line.substring(pos).c_str(), NULL, 10);
    
    return true;
}

bool ConfigManager::loadConfigFromSD() {
    if (!SD.begin(SD_CS_PIN)) {
        Serial.println(F("SD card not available for config load"));
        return false;
    }
    
    String configPath = String("/") + String(CONFIG_FILE_NAME);
    File file = SD.open(configPath.c_str(), FILE_READ);
    
    if (!file) {
        Serial.println(F("Config file not found, using defaults"));
        return false;
    }
    
    Serial.println(F("Loading config from SD..."));
    int supplyIdx = 0;
    int cardIdx = 0;
    
    while (file.available()) {
        String line = file.readStringUntil('\n');
        line.trim();
        
        if (line.length() == 0 || line.startsWith("#")) continue;
        
        if (line.startsWith("SUPPLY,") && supplyIdx < MAX_SUPPLIES_COUNT) {
            if (deserializeSupply(line, g_supplies[supplyIdx])) {
                supplyIdx++;
            }
        }
        else if (line.startsWith("CARD,") && cardIdx < MAX_ADMIN_COUNT) {
            if (deserializeCard(line, g_adminCards[cardIdx])) {
                cardIdx++;
            }
        }
    }
    
    g_supplyCount = supplyIdx;
    g_adminCardCount = cardIdx;
    
    file.close();
    
    Serial.print(F("Loaded "));
    Serial.print(supplyIdx);
    Serial.print(F(" supplies, "));
    Serial.print(cardIdx);
    Serial.println(F(" cards from SD"));
    
    return true;
}

bool ConfigManager::saveConfigToSD() {
    if (!SD.begin(SD_CS_PIN)) {
        Serial.println(F("SD card not available for config save"));
        return false;
    }
    
    String configPath = String("/") + String(CONFIG_FILE_NAME);
    String tempPath = String("/config.tmp");
    
    if (SD.exists(tempPath.c_str())) {
        SD.remove(tempPath.c_str());
    }
    
    File file = SD.open(tempPath.c_str(), FILE_WRITE);
    if (!file) {
        Serial.println(F("Failed to create temp config file"));
        return false;
    }
    
    file.println(F("# Lab Consumables Config File"));
    file.println(F("# Format: SUPPLY,type,name,unitWeight,lowThreshold,currentStock,reorderThreshold,enabled"));
    file.println(F("# Format: CARD,uid,name,isActive,validFrom,validUntil,isSuperAdmin"));
    file.println();
    
    Serial.println(F("Saving supplies to SD..."));
    for (int i = 0; i < g_supplyCount; i++) {
        String line;
        serializeSupply(g_supplies[i], line);
        file.println(line);
        Serial.println(line);
    }
    
    file.println();
    
    Serial.println(F("Saving admin cards to SD..."));
    for (int i = 0; i < g_adminCardCount; i++) {
        String line;
        serializeCard(g_adminCards[i], line);
        file.println(line);
        Serial.println(line);
    }
    
    file.close();
    
    if (SD.exists(configPath.c_str())) {
        SD.remove(configPath.c_str());
    }
    
    if (SD.rename(tempPath.c_str(), configPath.c_str())) {
        Serial.println(F("Config saved to SD successfully"));
        return true;
    } else {
        Serial.println(F("Failed to rename config file"));
        return false;
    }
}

bool ConfigManager::loadUsageFromSD() {
    if (!SD.begin(SD_CS_PIN)) {
        return false;
    }
    
    String usagePath = String("/") + String(USAGE_FILE_NAME);
    File file = SD.open(usagePath.c_str(), FILE_READ);
    
    if (!file) {
        Serial.println(F("Usage file not found"));
        return false;
    }
    
    int usageIdx = 0;
    while (file.available() && usageIdx < MAX_SUPPLIES_COUNT) {
        String line = file.readStringUntil('\n');
        line.trim();
        
        if (line.startsWith("USAGE,")) {
            if (deserializeUsage(line, g_usageRecords[usageIdx])) {
                usageIdx++;
            }
        }
    }
    
    file.close();
    Serial.print(F("Loaded "));
    Serial.print(usageIdx);
    Serial.println(F(" usage records"));
    
    return true;
}

bool ConfigManager::saveUsageToSD() {
    if (!SD.begin(SD_CS_PIN)) {
        return false;
    }
    
    String usagePath = String("/") + String(USAGE_FILE_NAME);
    String tempPath = String("/usage.tmp");
    
    if (SD.exists(tempPath.c_str())) {
        SD.remove(tempPath.c_str());
    }
    
    File file = SD.open(tempPath.c_str(), FILE_WRITE);
    if (!file) {
        return false;
    }
    
    file.println(F("# Usage Records"));
    file.println(F("# Format: USAGE,supplyType,totalTaken,lastCheckWeight,lastUpdated"));
    file.println();
    
    for (int i = 0; i < g_supplyCount; i++) {
        String line;
        serializeUsage(g_usageRecords[i], line);
        file.println(line);
    }
    
    file.close();
    
    if (SD.exists(usagePath.c_str())) {
        SD.remove(usagePath.c_str());
    }
    
    return SD.rename(tempPath.c_str(), usagePath.c_str());
}

bool ConfigManager::addSupply(const SupplyInfo_t& supply) {
    if (g_supplyCount >= MAX_SUPPLIES_COUNT) return false;
    g_supplies[g_supplyCount] = supply;
    g_supplies[g_supplyCount].type = g_supplyCount;
    g_supplyCount++;
    return true;
}

bool ConfigManager::updateSupply(int index, const SupplyInfo_t& supply) {
    if (index < 0 || index >= g_supplyCount) return false;
    g_supplies[index] = supply;
    return true;
}

bool ConfigManager::removeSupply(int index) {
    if (index < 0 || index >= g_supplyCount) return false;
    for (int i = index; i < g_supplyCount - 1; i++) {
        g_supplies[i] = g_supplies[i + 1];
        g_supplies[i].type = i;
    }
    g_supplyCount--;
    return true;
}

bool ConfigManager::enableSupply(int index, bool enabled) {
    if (index < 0 || index >= g_supplyCount) return false;
    g_supplies[index].enabled = enabled;
    return true;
}

bool ConfigManager::addAdminCard(const AdminCard_t& card) {
    if (g_adminCardCount >= MAX_ADMIN_COUNT) return false;
    g_adminCards[g_adminCardCount] = card;
    g_adminCardCount++;
    return true;
}

bool ConfigManager::updateAdminCard(int index, const AdminCard_t& card) {
    if (index < 0 || index >= g_adminCardCount) return false;
    g_adminCards[index] = card;
    return true;
}

bool ConfigManager::removeAdminCard(int index) {
    if (index < 0 || index >= g_adminCardCount) return false;
    for (int i = index; i < g_adminCardCount - 1; i++) {
        g_adminCards[i] = g_adminCards[i + 1];
    }
    g_adminCardCount--;
    return true;
}

int ConfigManager::findCardByUID(const byte* uid) {
    for (int i = 0; i < g_adminCardCount; i++) {
        bool match = true;
        for (int j = 0; j < 4; j++) {
            if (g_adminCards[i].uid[j] != uid[j]) {
                match = false;
                break;
            }
        }
        if (match) return i;
    }
    return -1;
}

void ConfigManager::updateUsage(byte supplyType, float weightTaken) {
    for (int i = 0; i < g_supplyCount; i++) {
        if (g_supplies[i].type == supplyType) {
            g_supplies[i].currentStock -= weightTaken;
            if (g_supplies[i].currentStock < 0) {
                g_supplies[i].currentStock = 0;
            }
            
            g_usageRecords[i].totalTaken += weightTaken;
            g_usageRecords[i].lastUpdated = millis();
            
            Serial.print(F("Updated usage for "));
            Serial.print(g_supplies[i].name);
            Serial.print(F(": taken "));
            Serial.print(weightTaken);
            Serial.print(F("g, remaining: "));
            Serial.print(g_supplies[i].currentStock);
            Serial.println(F("g"));
            
            saveUsageToSD();
            break;
        }
    }
}

bool ConfigManager::checkLowStock(byte supplyType) {
    for (int i = 0; i < g_supplyCount; i++) {
        if (g_supplies[i].type == supplyType && g_supplies[i].enabled) {
            return g_supplies[i].currentStock <= g_supplies[i].lowThreshold;
        }
    }
    return false;
}

bool ConfigManager::checkReorderNeeded(byte supplyType) {
    for (int i = 0; i < g_supplyCount; i++) {
        if (g_supplies[i].type == supplyType && g_supplies[i].enabled) {
            return g_supplies[i].currentStock <= g_supplies[i].reorderThreshold;
        }
    }
    return false;
}

float ConfigManager::getCurrentStock(byte supplyType) {
    for (int i = 0; i < g_supplyCount; i++) {
        if (g_supplies[i].type == supplyType) {
            return g_supplies[i].currentStock;
        }
    }
    return 0.0f;
}

void ConfigManager::getCurrentDateTime(DateTime_t& dt) {
    if (rtcManager != NULL && rtcManager->hasValidTime()) {
        if (rtcManager->readTime(dt)) {
            return;
        }
    }
    
    unsigned long elapsedMs = millis() - epochBase;
    unsigned long seconds = elapsedMs / 1000;
    
    dt = systemBaseTime;
    
    while (seconds >= 86400) {
        dt.day++;
        seconds -= 86400;
        
        bool isLeap = ((dt.year % 4 == 0 && dt.year % 100 != 0) || (dt.year % 400 == 0));
        int daysInMonth[] = {31,28,31,30,31,30,31,31,30,31,30,31};
        if (isLeap) daysInMonth[1] = 29;
        
        if (dt.day > daysInMonth[dt.month - 1]) {
            dt.day = 1;
            dt.month++;
            if (dt.month > 12) {
                dt.month = 1;
                dt.year++;
            }
        }
    }
    
    dt.hour += seconds / 3600;
    seconds %= 3600;
    dt.minute += seconds / 60;
    dt.second += seconds % 60;
    
    while (dt.second >= 60) {
        dt.second -= 60;
        dt.minute++;
    }
    while (dt.minute >= 60) {
        dt.minute -= 60;
        dt.hour++;
    }
    while (dt.hour >= 24) {
        dt.hour -= 24;
        dt.day++;
    }
}

void ConfigManager::setDateTime(const DateTime_t& dt) {
    systemBaseTime = dt;
    epochBase = millis();
}

bool ConfigManager::isDateAfter(const DateTime_t& checkDate, const DateTime_t& reference) {
    if (checkDate.year > reference.year) return true;
    if (checkDate.year < reference.year) return false;
    if (checkDate.month > reference.month) return true;
    if (checkDate.month < reference.month) return false;
    if (checkDate.day > reference.day) return true;
    if (checkDate.day < reference.day) return false;
    if (checkDate.hour > reference.hour) return true;
    if (checkDate.hour < reference.hour) return false;
    if (checkDate.minute > reference.minute) return true;
    if (checkDate.minute < reference.minute) return false;
    return checkDate.second > reference.second;
}

bool ConfigManager::isDateBefore(const DateTime_t& checkDate, const DateTime_t& reference) {
    return !isDateAfter(checkDate, reference);
}

bool ConfigManager::isCardValid(const AdminCard_t& card) {
    if (!card.isActive) return false;
    
    DateTime_t now;
    getCurrentDateTime(now);
    
    if (isDateBefore(now, card.validFrom)) {
        return false;
    }
    
    if (isDateAfter(now, card.validUntil)) {
        return false;
    }
    
    return true;
}

bool ConfigManager::isCardExpired(const AdminCard_t& card) {
    DateTime_t now;
    getCurrentDateTime(now);
    return isDateAfter(now, card.validUntil);
}

bool ConfigManager::isCardActivated(const AdminCard_t& card) {
    return card.isActive;
}

int ConfigManager::getEnabledSupplyCount() {
    int count = 0;
    for (int i = 0; i < g_supplyCount; i++) {
        if (g_supplies[i].enabled) {
            count++;
        }
    }
    return count;
}

bool ConfigManager::hasAnyEnabledSupply() {
    for (int i = 0; i < g_supplyCount; i++) {
        if (g_supplies[i].enabled) {
            return true;
        }
    }
    return false;
}

int ConfigManager::getFirstEnabledSupplyIndex() {
    for (int i = 0; i < g_supplyCount; i++) {
        if (g_supplies[i].enabled) {
            return i;
        }
    }
    return -1;
}

int ConfigManager::getNextEnabledSupplyIndex(int currentIndex, int direction) {
    if (!hasAnyEnabledSupply()) {
        return -1;
    }
    
    int nextIndex = currentIndex;
    int iterations = 0;
    
    while (iterations < g_supplyCount) {
        nextIndex += direction;
        
        if (nextIndex < 0) {
            nextIndex = g_supplyCount - 1;
        } else if (nextIndex >= g_supplyCount) {
            nextIndex = 0;
        }
        
        if (g_supplies[nextIndex].enabled) {
            return nextIndex;
        }
        
        iterations++;
    }
    
    return getFirstEnabledSupplyIndex();
}

float ConfigManager::getMaxTakeWeight(byte supplyType) {
    for (int i = 0; i < g_supplyCount; i++) {
        if (g_supplies[i].type == supplyType) {
            return g_supplies[i].maxTakeWeight;
        }
    }
    return 100.0f;
}

float ConfigManager::getAnomalyThreshold(byte supplyType) {
    for (int i = 0; i < g_supplyCount; i++) {
        if (g_supplies[i].type == supplyType) {
            return g_supplies[i].anomalyThreshold;
        }
    }
    return 3.0f;
}

bool ConfigManager::canUnlockSystem(const AdminCard_t& card) {
    if (!card.isActive) return false;
    if (card.isSuperAdmin) return true;
    if (card.hasUnlockPermission) return true;
    return false;
}

bool ConfigManager::canUnlockSystemByUID(const byte* uid) {
    int index = findCardByUID(uid);
    if (index < 0) return false;
    return canUnlockSystem(g_adminCards[index]);
}
