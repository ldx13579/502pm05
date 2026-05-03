#include <Arduino.h>
#include "config.h"
#include "rfid_manager.h"
#include "lcd_display.h"
#include "rotary_encoder.h"
#include "scale_manager.h"
#include "sd_logger.h"
#include "wifi_manager.h"
#include "config_manager.h"
#include "rtc_manager.h"
#include "buzzer_manager.h"
#include "anomaly_manager.h"

RFIDManager* g_rfidManager = NULL;
LCDDisplay* g_lcdDisplay = NULL;
RotaryEncoder* g_rotaryEncoder = NULL;
ScaleManager* g_scaleManager = NULL;
SDLogger* g_sdLogger = NULL;
WiFiManager* g_wifiManager = NULL;
ConfigManager* g_configManager = NULL;
RTCManager* g_rtcManager = NULL;
BuzzerManager* g_buzzerManager = NULL;
AnomalyManager* g_anomalyManager = NULL;

SystemState_t g_systemState = STATE_IDLE;
byte g_currentAdminUID[4] = {0};
int g_currentAdminIndex = -1;
int g_selectedSupplyIndex = 0;
float g_weightBefore = 0.0f;
float g_weightAfter = 0.0f;
float g_weightTaken = 0.0f;
unsigned long g_lastSyncTime = 0;
unsigned long g_stateEnterTime = 0;

int g_configMenuIndex = 0;
int g_configSubMenuIndex = 0;
int g_editValueIndex = 0;
bool g_isSuperAdmin = false;
SupplyInfo_t g_editingSupply;
AdminCard_t g_editingCard;

void initializeModules();
void stateMachineLoop();
bool checkAndSyncWiFi();
void resetOperation();
const char* getAdminNameFromUID(const byte* uid);
bool checkCardValidity(int cardIndex);
void checkLowStockAlerts();
void checkAllStocksOnStartup();
void showLowStockAlertIfNeeded(byte supplyType);
bool sendStockAlert(byte supplyType, int alertType);

void handleStateIdle();
void handleStateAuthenticating();
void handleStateMenuSelect(int direction, bool buttonPressed);
void handleStateWeighBefore(bool buttonPressed);
void handleStateWeighAfter(bool buttonPressed);
void handleStateLogging();
void handleStateSyncing();
void handleStateError();
void handleStateConfigMenu(int direction, bool buttonPressed);
void handleStateLowStockAlert(int direction, bool buttonPressed);
void handleStateLocked(int direction, bool buttonPressed);

void setup() {
    Serial.begin(9600);
    while (!Serial) { delay(10); }
    
    Serial.println(F("========================================"));
    Serial.println(F("  Lab Consumables Management Terminal"));
    Serial.println(F("  Version 2.0 (Enhanced)"));
    Serial.println(F("========================================"));
    Serial.println();
    
    initializeModules();
    
    checkAllStocksOnStartup();
    
    g_systemState = STATE_IDLE;
    g_stateEnterTime = millis();
    
    Serial.println(F("\nSystem ready! Waiting for RFID card..."));
}

void loop() {
    stateMachineLoop();
    g_rotaryEncoder->update();
    
    unsigned long currentTime = millis();
    if (currentTime - g_lastSyncTime > SYNC_INTERVAL_MS) {
        g_lastSyncTime = currentTime;
        if (g_systemState == STATE_IDLE) {
            checkAndSyncWiFi();
        }
    }
    
    delay(10);
}

void initializeModules() {
    Serial.println(F("\n--- Initializing Modules ---"));
    
    g_lcdDisplay = new LCDDisplay();
    g_lcdDisplay->begin();
    g_lcdDisplay->printTwoLines("Initializing...", "Please wait");
    
    g_rtcManager = new RTCManager();
    g_rtcManager->begin();
    
    g_buzzerManager = new BuzzerManager();
    g_buzzerManager->begin();
    
    g_anomalyManager = new AnomalyManager();
    g_anomalyManager->begin();
    
    g_rotaryEncoder = new RotaryEncoder();
    g_rotaryEncoder->begin();
    
    g_scaleManager = new ScaleManager();
    g_scaleManager->begin();
    
    g_rfidManager = new RFIDManager();
    g_rfidManager->begin();
    
    g_configManager = new ConfigManager();
    g_configManager->begin(g_rtcManager);
    
    g_sdLogger = new SDLogger();
    bool sdReady = g_sdLogger->begin();
    
    if (sdReady) {
        Serial.println(F("Loading config from SD card..."));
        if (g_configManager->loadConfigFromSD()) {
            Serial.println(F("Config loaded from SD"));
        } else {
            Serial.println(F("Using default config"));
        }
        g_configManager->loadUsageFromSD();
    } else {
        g_lcdDisplay->showError("SD Card Error");
        Serial.println(F("WARNING: SD card initialization failed!"));
        Serial.println(F("Logging will be disabled."));
        delay(2000);
    }
    
    g_wifiManager = new WiFiManager();
    if (g_wifiManager->begin()) {
        g_wifiManager->setServerConfig(SERVER_HOST, SERVER_PORT, SERVER_PATH);
        g_configManager->setWiFiManager(g_wifiManager);
        g_anomalyManager->setWiFiManager(g_wifiManager);
        g_anomalyManager->setConfigManager(g_configManager);
        g_anomalyManager->setBuzzerManager(g_buzzerManager);
        
        Serial.print(F("Attempting WiFi connection to: "));
        Serial.println(WIFI_SSID);
        
        if (g_wifiManager->connect(WIFI_SSID, WIFI_PASSWORD)) {
            Serial.println(F("WiFi connected successfully!"));
            
            if (g_rtcManager->isRTCExists() && !g_rtcManager->hasValidTime()) {
                Serial.println(F("Attempting NTP time sync..."));
                if (g_configManager->trySyncTimeFromNTP()) {
                    Serial.println(F("Time synchronized!"));
                } else {
                    Serial.println(F("NTP sync failed, using fallback time"));
                }
            }
        } else {
            Serial.println(F("WiFi connection failed. Will retry later."));
        }
    } else {
        Serial.println(F("ESP8266 not found. WiFi sync disabled."));
    }
    
    Serial.println(F("\n--- All modules initialized ---"));
}

void stateMachineLoop() {
    int encDirection = g_rotaryEncoder->getDirection();
    bool buttonPressed = g_rotaryEncoder->isButtonPressed();
    bool buttonLongPressed2s = g_rotaryEncoder->isButtonLongPressed(2000);
    bool buttonLongPressed5s = g_rotaryEncoder->isButtonLongPressed(LOCK_RESET_DURATION_MS);
    
    if (g_anomalyManager->isSystemLocked()) {
        handleStateLocked(encDirection, buttonLongPressed5s);
        return;
    }
    
    if (buttonLongPressed2s && g_systemState != STATE_IDLE) {
        Serial.println(F("Long press detected - returning to IDLE"));
        resetOperation();
        return;
    }
    
    switch (g_systemState) {
        case STATE_IDLE:
            handleStateIdle();
            break;
            
        case STATE_AUTHENTICATING:
            handleStateAuthenticating();
            break;
            
        case STATE_MENU_SELECT:
            handleStateMenuSelect(encDirection, buttonPressed);
            break;
            
        case STATE_WEIGH_BEFORE:
            handleStateWeighBefore(buttonPressed);
            break;
            
        case STATE_WEIGH_AFTER:
            handleStateWeighAfter(buttonPressed);
            break;
            
        case STATE_LOGGING:
            handleStateLogging();
            break;
            
        case STATE_SYNCING:
            handleStateSyncing();
            break;
            
        case STATE_CONFIG_MENU:
            handleStateConfigMenu(encDirection, buttonPressed);
            break;
            
        case STATE_LOW_STOCK_ALERT:
            handleStateLowStockAlert(encDirection, buttonPressed);
            break;
            
        case STATE_ERROR:
            handleStateError();
            break;
            
        default:
            handleStateError();
            break;
    }
}

bool checkCardValidity(int cardIndex) {
    if (cardIndex < 0 || cardIndex >= g_adminCardCount) {
        return false;
    }
    
    AdminCard_t& card = g_adminCards[cardIndex];
    
    if (!card.isActive) {
        Serial.println(F("Card is deactivated"));
        g_lcdDisplay->showCardDeactivated();
        return false;
    }
    
    if (g_configManager->isCardExpired(card)) {
        Serial.println(F("Card has expired"));
        g_lcdDisplay->showCardExpired();
        return false;
    }
    
    if (!g_configManager->isCardValid(card)) {
        Serial.println(F("Card is not within valid date range"));
        return false;
    }
    
    return true;
}

void checkLowStockAlerts() {
    for (int i = 0; i < g_supplyCount; i++) {
        if (g_supplies[i].enabled && g_configManager->checkLowStock(g_supplies[i].type)) {
            Serial.print(F("LOW STOCK ALERT: "));
            Serial.print(g_supplies[i].name);
            Serial.print(F(" - "));
            Serial.print(g_supplies[i].currentStock);
            Serial.println(F("g remaining"));
        }
    }
}

void showLowStockAlertIfNeeded(byte supplyType) {
    for (int i = 0; i < g_supplyCount; i++) {
        if (g_supplies[i].type == supplyType && g_supplies[i].enabled) {
            if (g_configManager->checkReorderNeeded(supplyType)) {
                Serial.println(F("=== REORDER NEEDED ==="));
                g_lcdDisplay->showReorderAlert(g_supplies[i].name, g_supplies[i].currentStock);
                sendStockAlert(supplyType, ALERT_TYPE_REORDER);
                delay(3000);
            }
            else if (g_configManager->checkLowStock(supplyType)) {
                Serial.println(F("=== LOW STOCK ALERT ==="));
                g_lcdDisplay->showLowStockAlert(g_supplies[i].name, g_supplies[i].currentStock);
                sendStockAlert(supplyType, ALERT_TYPE_LOW_STOCK);
                delay(2000);
            }
            break;
        }
    }
}

bool sendStockAlert(byte supplyType, int alertType) {
    if (g_wifiManager == NULL || !g_wifiManager->isConnected()) {
        Serial.println(F("WiFi not connected, cannot send stock alert"));
        return false;
    }
    
    String supplyName = "Unknown";
    float currentStock = 0.0f;
    float threshold = 0.0f;
    
    for (int i = 0; i < g_supplyCount; i++) {
        if (g_supplies[i].type == supplyType) {
            supplyName = g_supplies[i].name;
            currentStock = g_supplies[i].currentStock;
            if (alertType == ALERT_TYPE_REORDER) {
                threshold = g_supplies[i].reorderThreshold;
            } else {
                threshold = g_supplies[i].lowThreshold;
            }
            break;
        }
    }
    
    String jsonBody;
    jsonBody = "{";
    jsonBody += "\"alert_type\":";
    jsonBody += String(alertType);
    jsonBody += ",\"supply_type\":";
    jsonBody += String(supplyType);
    jsonBody += ",\"supply_name\":\"";
    jsonBody += supplyName;
    jsonBody += "\",\"current_stock\":";
    jsonBody += String(currentStock);
    jsonBody += ",\"threshold\":";
    jsonBody += String(threshold);
    jsonBody += ",\"timestamp\":\"";
    
    DateTime_t dt;
    g_configManager->getCurrentDateTime(dt);
    char timeStr[32];
    snprintf(timeStr, sizeof(timeStr), "%04d-%02d-%02d %02d:%02d:%02d",
             dt.year, dt.month, dt.day, dt.hour, dt.minute, dt.second);
    jsonBody += timeStr;
    jsonBody += "\"}";
    
    Serial.print(F("Sending stock alert: "));
    Serial.println(jsonBody);
    
    bool result = g_wifiManager->httpPost(SERVER_HOST, SERVER_PORT, ALERT_API_PATH,
                                           "application/json", jsonBody.c_str());
    
    if (result) {
        Serial.println(F("Stock alert sent successfully"));
    } else {
        Serial.println(F("Failed to send stock alert"));
    }
    
    return result;
}

void checkAllStocksOnStartup() {
    Serial.println(F("\n--- Checking Stock Levels ---"));
    
    int alertsTriggered = 0;
    
    for (int i = 0; i < g_supplyCount; i++) {
        if (!g_supplies[i].enabled) {
            continue;
        }
        
        byte supplyType = g_supplies[i].type;
        const char* supplyName = g_supplies[i].name;
        float currentStock = g_supplies[i].currentStock;
        float reorderThreshold = g_supplies[i].reorderThreshold;
        float lowThreshold = g_supplies[i].lowThreshold;
        
        Serial.print(F("Checking "));
        Serial.print(supplyName);
        Serial.print(F(": "));
        Serial.print(currentStock);
        Serial.print(F("g (reorder="));
        Serial.print(reorderThreshold);
        Serial.print(F(", low="));
        Serial.print(lowThreshold);
        Serial.println(F(")"));
        
        if (currentStock <= reorderThreshold) {
            Serial.print(F("==> REORDER NEEDED for "));
            Serial.println(supplyName);
            
            sendStockAlert(supplyType, ALERT_TYPE_REORDER);
            alertsTriggered++;
            
            if (alertsTriggered <= 3) {
                g_lcdDisplay->showReorderAlert(supplyName, currentStock);
                delay(2000);
            }
        }
        else if (currentStock <= lowThreshold) {
            Serial.print(F("==> LOW STOCK for "));
            Serial.println(supplyName);
            
            sendStockAlert(supplyType, ALERT_TYPE_LOW_STOCK);
            alertsTriggered++;
            
            if (alertsTriggered <= 3) {
                g_lcdDisplay->showLowStockAlert(supplyName, currentStock);
                delay(2000);
            }
        }
    }
    
    if (alertsTriggered == 0) {
        Serial.println(F("All stock levels are normal"));
        g_lcdDisplay->printTwoLines("Stock Check", "All Normal");
        delay(1500);
    } else {
        Serial.print(F("Stock check complete. "));
        Serial.print(alertsTriggered);
        Serial.println(F(" alerts triggered."));
    }
}

void handleStateLocked(int direction, bool buttonLongPressed5s) {
    static unsigned long lastDisplayUpdate = 0;
    static unsigned long buttonHoldStartTime = 0;
    static bool buttonWasPressed = false;
    
    unsigned long currentTime = millis();
    
    if (g_anomalyManager->isSystemLocked()) {
        g_anomalyManager->update();
    }
    
    if (currentTime - lastDisplayUpdate > 1000) {
        lastDisplayUpdate = currentTime;
        g_lcdDisplay->showLockedScreen(g_anomalyManager->getLockStatus().lockReasonText);
    }
    
    bool buttonPressed = g_rotaryEncoder->isButtonPressed();
    
    if (buttonPressed && !buttonWasPressed) {
        buttonHoldStartTime = currentTime;
        buttonWasPressed = true;
        Serial.println(F("Button pressed - hold 5s to unlock"));
    }
    
    if (!buttonPressed && buttonWasPressed) {
        buttonHoldStartTime = 0;
        buttonWasPressed = false;
    }
    
    if (buttonPressed && buttonWasPressed && buttonHoldStartTime > 0) {
        unsigned long holdDuration = currentTime - buttonHoldStartTime;
        int progress = (holdDuration * 100) / LOCK_RESET_DURATION_MS;
        
        if (progress >= 100) {
            Serial.println(F("Unlock duration reached"));
        } else {
            g_lcdDisplay->showUnlockingProgress(progress);
        }
    }
    
    if (buttonLongPressed5s) {
        Serial.println(F("Attempting to unlock system..."));
        
        bool canUnlock = false;
        
        if (g_currentAdminIndex >= 0) {
            if (g_configManager->canUnlockSystem(g_adminCards[g_currentAdminIndex])) {
                canUnlock = true;
                Serial.println(F("Current admin has unlock permission - allowing unlock"));
            }
        }
        
        if (!canUnlock) {
            Serial.println(F("Checking for RFID card..."));
            if (g_rfidManager->isCardPresent()) {
                byte uid[4];
                if (g_rfidManager->readCardUID(uid, sizeof(uid))) {
                    if (g_configManager->canUnlockSystemByUID(uid)) {
                        canUnlock = true;
                        Serial.println(F("Unlock permission card detected - allowing unlock"));
                    }
                }
                g_rfidManager->haltCard();
            }
        }
        
        if (canUnlock) {
            g_anomalyManager->tryUnlock();
            g_anomalyManager->clearOperationHistory();
            resetOperation();
            Serial.println(F("System UNLOCKED successfully"));
        } else {
            Serial.println(F("UNLOCK DENIED: Unlock permission required"));
            g_buzzerManager->playSound(BUZZER_SOUND_ERROR);
            g_lcdDisplay->showLockedScreen("Admin Card Needed");
            delay(2000);
        }
        
        buttonWasPressed = false;
        buttonHoldStartTime = 0;
    }
}

void handleStateIdle() {
    static unsigned long lastDisplayUpdate = 0;
    unsigned long currentTime = millis();
    
    if (currentTime - lastDisplayUpdate > 1000) {
        lastDisplayUpdate = currentTime;
        g_lcdDisplay->showIdleScreen();
    }
    
    if (g_rfidManager->isCardPresent()) {
        byte uid[4];
        if (g_rfidManager->readCardUID(uid, sizeof(uid))) {
            g_rfidManager->dumpUIDToSerial(uid, 4);
            memcpy(g_currentAdminUID, uid, 4);
            g_systemState = STATE_AUTHENTICATING;
            g_stateEnterTime = currentTime;
            g_lcdDisplay->showWaitingForCard();
        }
        g_rfidManager->haltCard();
    }
}

void handleStateAuthenticating() {
    int cardIndex = g_rfidManager->getCardIndexByUID(g_currentAdminUID);
    
    if (cardIndex >= 0) {
        if (!checkCardValidity(cardIndex)) {
            delay(3000);
            resetOperation();
            return;
        }
        
        g_currentAdminIndex = cardIndex;
        g_isSuperAdmin = g_adminCards[cardIndex].isSuperAdmin;
        
        const char* adminName = g_adminCards[cardIndex].name;
        Serial.print(F("Authentication successful. Welcome, "));
        Serial.println(adminName);
        
        g_lcdDisplay->showAuthSuccess(adminName);
        delay(2000);
        
        g_selectedSupplyIndex = 0;
        g_configMenuIndex = 0;
        
        if (g_isSuperAdmin) {
            Serial.println(F("Super Admin detected - Config menu available"));
        }
        
        g_systemState = STATE_MENU_SELECT;
        g_stateEnterTime = millis();
        g_lcdDisplay->showSupplyMenu(g_selectedSupplyIndex);
    } else {
        Serial.println(F("Authentication failed - Unknown card"));
        g_lcdDisplay->showAuthFailed();
        delay(2000);
        resetOperation();
    }
}

void handleStateMenuSelect(int direction, bool buttonPressed) {
    static bool menuNeedsUpdate = true;
    static unsigned long lastLongPressCheck = 0;
    static bool initialized = false;
    
    unsigned long currentTime = millis();
    bool configModeAvailable = g_isSuperAdmin;
    
    if (!initialized) {
        if (!g_configManager->hasAnyEnabledSupply()) {
            Serial.println(F("ERROR: No supplies enabled!"));
            g_lcdDisplay->showError("No Items Enabled");
            delay(2000);
            if (g_isSuperAdmin) {
                Serial.println(F("Super Admin: Entering config menu..."));
                g_configMenuIndex = 0;
                g_systemState = STATE_CONFIG_MENU;
                g_lcdDisplay->showConfigMenu(g_configMenuIndex);
                return;
            }
            resetOperation();
            return;
        }
        
        int firstEnabled = g_configManager->getFirstEnabledSupplyIndex();
        if (firstEnabled >= 0) {
            g_selectedSupplyIndex = firstEnabled;
        }
        menuNeedsUpdate = true;
        initialized = true;
    }
    
    if (g_rotaryEncoder->isButtonLongPressed(1000) && configModeAvailable) {
        if (currentTime - lastLongPressCheck > 2000) {
            lastLongPressCheck = currentTime;
            Serial.println(F("Entering Configuration Menu (Super Admin)"));
            g_configMenuIndex = 0;
            g_systemState = STATE_CONFIG_MENU;
            g_lcdDisplay->showConfigMenu(g_configMenuIndex);
            return;
        }
    }
    
    if (direction != 0) {
        int nextIndex = g_configManager->getNextEnabledSupplyIndex(g_selectedSupplyIndex, direction);
        if (nextIndex >= 0) {
            g_selectedSupplyIndex = nextIndex;
            menuNeedsUpdate = true;
        }
    }
    
    if (menuNeedsUpdate) {
        if (g_configManager->hasAnyEnabledSupply()) {
            g_lcdDisplay->showSupplyMenu(g_selectedSupplyIndex);
            Serial.print(F("Selected supply: "));
            Serial.println(g_supplies[g_selectedSupplyIndex].name);
        }
        menuNeedsUpdate = false;
    }
    
    if (buttonPressed) {
        if (!g_configManager->hasAnyEnabledSupply()) {
            g_lcdDisplay->showError("No Items Enabled");
            delay(1000);
            return;
        }
        
        Serial.println(F("Supply selected, proceeding to weigh..."));
        g_lcdDisplay->showSelectedSupply(g_supplies[g_selectedSupplyIndex].name);
        delay(1000);
        
        initialized = false;
        g_systemState = STATE_WEIGH_BEFORE;
        g_stateEnterTime = millis();
        g_lcdDisplay->showWeightBefore(0.0f);
    }
}

void handleStateWeighBefore(bool buttonPressed) {
    static unsigned long lastWeightUpdate = 0;
    unsigned long currentTime = millis();
    
    if (currentTime - lastWeightUpdate > 500) {
        lastWeightUpdate = currentTime;
        g_weightBefore = g_scaleManager->getWeight(3);
        g_lcdDisplay->showWeightBefore(g_weightBefore);
        
        Serial.print(F("Current weight: "));
        Serial.print(g_weightBefore);
        Serial.println(F(" g"));
    }
    
    if (buttonPressed) {
        Serial.print(F("Weight before takeout confirmed: "));
        Serial.print(g_weightBefore);
        Serial.println(F(" g"));
        
        g_lcdDisplay->printTwoLines("Take items, then", "press OK");
        delay(2000);
        
        g_systemState = STATE_WEIGH_AFTER;
        g_stateEnterTime = millis();
        g_lcdDisplay->showWeightAfter(0.0f);
    }
}

void handleStateWeighAfter(bool buttonPressed) {
    static unsigned long lastWeightUpdate = 0;
    unsigned long currentTime = millis();
    
    if (currentTime - lastWeightUpdate > 500) {
        lastWeightUpdate = currentTime;
        g_weightAfter = g_scaleManager->getWeight(3);
        g_lcdDisplay->showWeightAfter(g_weightAfter);
        
        Serial.print(F("Current weight: "));
        Serial.print(g_weightAfter);
        Serial.println(F(" g"));
    }
    
    if (buttonPressed) {
        g_weightTaken = g_scaleManager->calculateDifference(g_weightBefore, g_weightAfter);
        
        Serial.print(F("Weight after takeout confirmed: "));
        Serial.print(g_weightAfter);
        Serial.println(F(" g"));
        Serial.print(F("Weight taken: "));
        Serial.print(g_weightTaken);
        Serial.println(F(" g"));
        
        if (g_weightTaken > 0) {
            byte supplyType = g_supplies[g_selectedSupplyIndex].type;
            g_configManager->updateUsage(supplyType, g_weightTaken);
            g_configManager->saveConfigToSD();
            
            AnomalyType_t anomalyType;
            if (g_anomalyManager->checkForAnomaly(g_currentAdminUID, g_weightTaken, anomalyType)) {
                Serial.println(F("ANOMALY DETECTED! Locking system..."));
                g_anomalyManager->lockSystem(anomalyType);
                g_lcdDisplay->showLockedScreen(g_anomalyManager->getLockStatus().lockReasonText);
                return;
            }
            
            g_anomalyManager->recordOperation(g_currentAdminUID, supplyType, g_weightTaken);
        }
        
        g_lcdDisplay->showWeightTaken(g_weightTaken);
        delay(2000);
        
        if (g_weightTaken > 0) {
            showLowStockAlertIfNeeded(g_supplies[g_selectedSupplyIndex].type);
        }
        
        g_systemState = STATE_LOGGING;
        g_stateEnterTime = millis();
    }
}

void handleStateLogging() {
    g_lcdDisplay->showLogging();
    
    LogRecord_t record;
    memset(&record, 0, sizeof(record));
    
    strncpy(record.timestamp, "", sizeof(record.timestamp));
    memcpy(record.adminId, g_currentAdminUID, 4);
    record.supplyType = g_supplies[g_selectedSupplyIndex].type;
    record.weightBefore = g_weightBefore;
    record.weightAfter = g_weightAfter;
    record.weightTaken = g_weightTaken;
    record.isSynced = false;
    
    bool logSuccess = false;
    if (g_sdLogger->isCardPresent()) {
        logSuccess = g_sdLogger->writeLog(record);
    } else {
        Serial.println(F("WARNING: No SD card, cannot log!"));
        g_lcdDisplay->showError("No SD Card!");
        delay(3000);
    }
    
    if (logSuccess) {
        Serial.println(F("Record logged successfully"));
        
        if (g_wifiManager->isConnected()) {
            g_systemState = STATE_SYNCING;
            g_stateEnterTime = millis();
        } else {
            g_lcdDisplay->printTwoLines("Record Saved", "WiFi not avail");
            delay(2000);
            resetOperation();
        }
    } else {
        g_lcdDisplay->showError("Log Failed!");
        delay(2000);
        resetOperation();
    }
}

void handleStateSyncing() {
    g_lcdDisplay->showSyncing();
    
    bool syncResult = g_wifiManager->syncUnsyncedRecords(*g_sdLogger);
    
    if (syncResult) {
        Serial.println(F("Sync completed"));
        g_lcdDisplay->showSyncSuccess();
    } else {
        Serial.println(F("Sync failed or no records to sync"));
        g_lcdDisplay->showSyncFailed();
    }
    
    delay(2000);
    resetOperation();
}

void handleStateConfigMenu(int direction, bool buttonPressed) {
    static bool menuNeedsUpdate = true;
    const int MENU_COUNT = 4;
    
    if (direction != 0) {
        g_configMenuIndex += direction;
        if (g_configMenuIndex < 0) g_configMenuIndex = MENU_COUNT - 1;
        if (g_configMenuIndex >= MENU_COUNT) g_configMenuIndex = 0;
        menuNeedsUpdate = true;
    }
    
    if (menuNeedsUpdate) {
        g_lcdDisplay->showConfigMenu(g_configMenuIndex);
        menuNeedsUpdate = false;
    }
    
    if (buttonPressed) {
        switch (g_configMenuIndex) {
            case 0:
                Serial.println(F("Config: Supplies"));
                g_configSubMenuIndex = 0;
                break;
                
            case 1:
                Serial.println(F("Config: Cards"));
                g_configSubMenuIndex = 0;
                break;
                
            case 2:
                Serial.println(F("Config: Thresholds"));
                g_configSubMenuIndex = 0;
                break;
                
            case 3:
                Serial.println(F("Exiting Config Menu"));
                g_configManager->saveConfigToSD();
                g_systemState = STATE_MENU_SELECT;
                g_lcdDisplay->showSupplyMenu(g_selectedSupplyIndex);
                break;
        }
    }
}

void handleStateLowStockAlert(int direction, bool buttonPressed) {
    if (buttonPressed) {
        resetOperation();
    }
}

void handleStateError() {
    static unsigned long errorStartTime = 0;
    if (errorStartTime == 0) {
        errorStartTime = millis();
    }
    
    if (millis() - errorStartTime > 5000) {
        errorStartTime = 0;
        resetOperation();
    }
}

bool checkAndSyncWiFi() {
    if (!g_wifiManager->isConnected()) {
        Serial.println(F("Attempting WiFi connection for sync..."));
        if (!g_wifiManager->connect(WIFI_SSID, WIFI_PASSWORD)) {
            Serial.println(F("WiFi connection failed, sync skipped"));
            return false;
        }
    }
    
    int unsynced = g_sdLogger->getUnsyncedCount();
    if (unsynced > 0) {
        Serial.print(F("Found "));
        Serial.print(unsynced);
        Serial.println(F(" unsynced records. Starting sync..."));
        
        g_wifiManager->syncUnsyncedRecords(*g_sdLogger);
        return true;
    }
    
    checkLowStockAlerts();
    
    return false;
}

void resetOperation() {
    memset(g_currentAdminUID, 0, sizeof(g_currentAdminUID));
    g_currentAdminIndex = -1;
    g_selectedSupplyIndex = 0;
    g_weightBefore = 0.0f;
    g_weightAfter = 0.0f;
    g_weightTaken = 0.0f;
    g_configMenuIndex = 0;
    g_configSubMenuIndex = 0;
    g_isSuperAdmin = false;
    
    g_rotaryEncoder->reset();
    
    g_systemState = STATE_IDLE;
    g_stateEnterTime = millis();
    
    Serial.println(F("\nOperation reset. Waiting for RFID card..."));
}

const char* getAdminNameFromUID(const byte* uid) {
    return g_rfidManager->getAdminName(uid);
}
