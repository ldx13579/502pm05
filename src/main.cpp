#include <Arduino.h>
#include "config.h"
#include "rfid_manager.h"
#include "lcd_display.h"
#include "rotary_encoder.h"
#include "scale_manager.h"
#include "sd_logger.h"
#include "wifi_manager.h"

// ========== 全局对象 ==========
RFIDManager* g_rfidManager = NULL;
LCDDisplay* g_lcdDisplay = NULL;
RotaryEncoder* g_rotaryEncoder = NULL;
ScaleManager* g_scaleManager = NULL;
SDLogger* g_sdLogger = NULL;
WiFiManager* g_wifiManager = NULL;

// ========== 系统状态变量 ==========
SystemState_t g_systemState = STATE_IDLE;
byte g_currentAdminUID[4] = {0};
int g_selectedSupplyIndex = 0;
float g_weightBefore = 0.0f;
float g_weightAfter = 0.0f;
float g_weightTaken = 0.0f;
unsigned long g_lastSyncTime = 0;
unsigned long g_stateEnterTime = 0;

// ========== 函数声明 ==========
void initializeModules();
void stateMachineLoop();
bool checkAndSyncWiFi();
void resetOperation();
const char* getAdminNameFromUID(const byte* uid);

void handleStateIdle();
void handleStateAuthenticating();
void handleStateMenuSelect(int direction, bool buttonPressed);
void handleStateWeighBefore(bool buttonPressed);
void handleStateWeighAfter(bool buttonPressed);
void handleStateLogging();
void handleStateSyncing();
void handleStateError();

void setup() {
    Serial.begin(9600);
    while (!Serial) { delay(10); }
    
    Serial.println(F("========================================"));
    Serial.println(F("  Lab Consumables Management Terminal"));
    Serial.println(F("  Version 1.0"));
    Serial.println(F("========================================"));
    Serial.println();
    
    initializeModules();
    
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
    
    g_rotaryEncoder = new RotaryEncoder();
    g_rotaryEncoder->begin();
    
    g_scaleManager = new ScaleManager();
    g_scaleManager->begin();
    
    g_rfidManager = new RFIDManager();
    g_rfidManager->begin();
    
    g_sdLogger = new SDLogger();
    if (!g_sdLogger->begin()) {
        g_lcdDisplay->showError("SD Card Error");
        Serial.println(F("WARNING: SD card initialization failed!"));
        Serial.println(F("Logging will be disabled."));
    }
    
    g_wifiManager = new WiFiManager();
    if (g_wifiManager->begin()) {
        g_wifiManager->setServerConfig(SERVER_HOST, SERVER_PORT, SERVER_PATH);
        
        Serial.print(F("Attempting WiFi connection to: "));
        Serial.println(WIFI_SSID);
        
        if (g_wifiManager->connect(WIFI_SSID, WIFI_PASSWORD)) {
            Serial.println(F("WiFi connected successfully!"));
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
    bool buttonLongPressed = g_rotaryEncoder->isButtonLongPressed(2000);
    
    if (buttonLongPressed && g_systemState != STATE_IDLE) {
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
            
        case STATE_ERROR:
            handleStateError();
            break;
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
    if (g_rfidManager->authenticateCard(g_currentAdminUID)) {
        const char* adminName = g_rfidManager->getAdminName(g_currentAdminUID);
        Serial.print(F("Authentication successful. Welcome, "));
        Serial.println(adminName);
        
        g_lcdDisplay->showAuthSuccess(adminName);
        delay(2000);
        
        g_selectedSupplyIndex = 0;
        g_systemState = STATE_MENU_SELECT;
        g_stateEnterTime = millis();
        g_lcdDisplay->showSupplyMenu(g_selectedSupplyIndex);
    } else {
        Serial.println(F("Authentication failed"));
        g_lcdDisplay->showAuthFailed();
        delay(2000);
        resetOperation();
    }
}

void handleStateMenuSelect(int direction, bool buttonPressed) {
    static bool menuNeedsUpdate = true;
    
    if (direction != 0) {
        g_selectedSupplyIndex += direction;
        
        if (g_selectedSupplyIndex < 0) {
            g_selectedSupplyIndex = g_supplyCount - 1;
        } else if (g_selectedSupplyIndex >= g_supplyCount) {
            g_selectedSupplyIndex = 0;
        }
        
        menuNeedsUpdate = true;
    }
    
    if (menuNeedsUpdate) {
        g_lcdDisplay->showSupplyMenu(g_selectedSupplyIndex);
        menuNeedsUpdate = false;
        
        Serial.print(F("Selected supply: "));
        Serial.println(g_supplies[g_selectedSupplyIndex].name);
    }
    
    if (buttonPressed) {
        Serial.println(F("Supply selected, proceeding to weigh..."));
        g_lcdDisplay->showSelectedSupply(g_supplies[g_selectedSupplyIndex].name);
        delay(1000);
        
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
        
        g_lcdDisplay->printTwoLines("Place items on", "scale, press OK");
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
        
        g_lcdDisplay->showWeightTaken(g_weightTaken);
        delay(2000);
        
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
    
    return false;
}

void resetOperation() {
    memset(g_currentAdminUID, 0, sizeof(g_currentAdminUID));
    g_selectedSupplyIndex = 0;
    g_weightBefore = 0.0f;
    g_weightAfter = 0.0f;
    g_weightTaken = 0.0f;
    
    g_rotaryEncoder->reset();
    
    g_systemState = STATE_IDLE;
    g_stateEnterTime = millis();
    
    Serial.println(F("\nOperation reset. Waiting for RFID card..."));
}

const char* getAdminNameFromUID(const byte* uid) {
    return g_rfidManager->getAdminName(uid);
}
