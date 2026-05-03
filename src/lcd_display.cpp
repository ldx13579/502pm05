#include "lcd_display.h"

// 自定义字符定义 (5x8像素)
const byte CHAR_ARROW_UP_DATA[] = {
    B00000, B00100, B01110, B11111, B00000, B00000, B00000, B00000
};

const byte CHAR_ARROW_DOWN_DATA[] = {
    B00000, B00000, B00000, B00000, B11111, B01110, B00100, B00000
};

const byte CHAR_CHECK_DATA[] = {
    B00000, B00001, B00011, B10110, B11100, B01000, B00000, B00000
};

const byte CHAR_CROSS_DATA[] = {
    B00000, B10001, B01010, B00100, B01010, B10001, B00000, B00000
};

const byte CHAR_WIFI_DATA[] = {
    B00000, B00000, B01110, B10001, B00100, B01110, B00000, B00000
};

const byte CHAR_SD_DATA[] = {
    B11111, B10001, B10001, B10001, B10001, B11111, B00000, B00000
};

LCDDisplay::LCDDisplay() {
    lcd = new LiquidCrystal(LCD_RS, LCD_EN, LCD_D4, LCD_D5, LCD_D6, LCD_D7);
}

LCDDisplay::~LCDDisplay() {
    delete lcd;
}

bool LCDDisplay::begin() {
    lcd->begin(LCD_COLS, LCD_ROWS);
    createCustomChars();
    clear();
    Serial.println(F("LCD Display initialized"));
    return true;
}

void LCDDisplay::createCustomChars() {
    lcd->createChar(CHAR_ARROW_UP, (byte*)CHAR_ARROW_UP_DATA);
    lcd->createChar(CHAR_ARROW_DOWN, (byte*)CHAR_ARROW_DOWN_DATA);
    lcd->createChar(CHAR_CHECK, (byte*)CHAR_CHECK_DATA);
    lcd->createChar(CHAR_CROSS, (byte*)CHAR_CROSS_DATA);
    lcd->createChar(CHAR_WIFI, (byte*)CHAR_WIFI_DATA);
    lcd->createChar(CHAR_SD, (byte*)CHAR_SD_DATA);
}

void LCDDisplay::clear() {
    lcd->clear();
}

void LCDDisplay::printCentered(const char* text, byte row) {
    int len = strlen(text);
    int col = (LCD_COLS - len) / 2;
    if (col < 0) col = 0;
    lcd->setCursor(col, row);
    lcd->print(text);
}

void LCDDisplay::printRow(const char* text, byte row, byte col) {
    lcd->setCursor(col, row);
    lcd->print(text);
}

void LCDDisplay::printTwoLines(const char* line1, const char* line2) {
    clear();
    printCentered(line1, 0);
    printCentered(line2, 1);
}

void LCDDisplay::showIdleScreen() {
    printTwoLines("Lab Consumables", "Scan RFID Card");
}

void LCDDisplay::showWaitingForCard() {
    printTwoLines("Waiting...", "Present RFID Card");
}

void LCDDisplay::showAuthSuccess(const char* adminName) {
    clear();
    printRow("Welcome:", 0);
    printRow(adminName, 1);
}

void LCDDisplay::showAuthFailed() {
    clear();
    lcd->write(CHAR_CROSS);
    printRow(" Access Denied", 0);
    printRow("Invalid Card", 1);
}

void LCDDisplay::showSupplyMenu(int selectedIndex) {
    clear();
    
    if (selectedIndex < 0 || selectedIndex >= g_supplyCount) {
        selectedIndex = 0;
    }
    
    if (selectedIndex > 0) {
        lcd->setCursor(0, 0);
        lcd->write(CHAR_ARROW_UP);
    }
    
    lcd->setCursor(1, 0);
    if (selectedIndex > 0) {
        lcd->print(g_supplies[selectedIndex - 1].name);
    }
    
    lcd->setCursor(0, 1);
    lcd->print("> ");
    lcd->print(g_supplies[selectedIndex].name);
    
    if (selectedIndex < g_supplyCount - 1) {
        lcd->setCursor(15, 1);
        lcd->write(CHAR_ARROW_DOWN);
    }
}

void LCDDisplay::showSelectedSupply(const char* supplyName) {
    clear();
    printRow("Selected:", 0);
    printRow(supplyName, 1);
}

void LCDDisplay::showWeight(float weight, const char* message) {
    clear();
    printRow(message, 0);
    
    char buffer[16];
    dtostrf(weight, 7, 2, buffer);
    lcd->setCursor(4, 1);
    lcd->print(buffer);
    lcd->print(" g");
}

void LCDDisplay::showWeightBefore(float weight) {
    showWeight(weight, "Before Takeout:");
}

void LCDDisplay::showWeightAfter(float weight) {
    showWeight(weight, "After Takeout:");
}

void LCDDisplay::showWeightTaken(float weight) {
    char buffer[32];
    snprintf(buffer, sizeof(buffer), "Taken: %.2f g", weight);
    printTwoLines("Operation Complete", buffer);
}

void LCDDisplay::showLogging() {
    clear();
    lcd->write(CHAR_SD);
    printRow(" Saving Log...", 0);
    printRow("Please wait", 1);
}

void LCDDisplay::showSyncing() {
    clear();
    lcd->write(CHAR_WIFI);
    printRow(" Syncing Data...", 0);
    printRow("Please wait", 1);
}

void LCDDisplay::showSyncSuccess() {
    clear();
    lcd->write(CHAR_CHECK);
    printRow(" Sync Complete", 0);
    printRow("Data uploaded", 1);
}

void LCDDisplay::showSyncFailed() {
    clear();
    lcd->write(CHAR_CROSS);
    printRow(" Sync Failed", 0);
    printRow("Will retry later", 1);
}

void LCDDisplay::showError(const char* errorMsg) {
    printTwoLines("ERROR:", errorMsg);
}

void LCDDisplay::showCardExpired() {
    clear();
    lcd->write(CHAR_CROSS);
    printRow(" Card Expired", 0);
    printRow("Contact Admin", 1);
}

void LCDDisplay::showCardDeactivated() {
    clear();
    lcd->write(CHAR_CROSS);
    printRow(" Card Disabled", 0);
    printRow("Access Denied", 1);
}

void LCDDisplay::showConfigMenu(int selectedIndex) {
    clear();
    
    const char* menuItems[] = {
        "Supplies",
        "Cards",
        "Thresholds",
        "Exit Config"
    };
    
    int menuCount = 4;
    
    if (selectedIndex < 0) selectedIndex = 0;
    if (selectedIndex >= menuCount) selectedIndex = menuCount - 1;
    
    if (selectedIndex > 0) {
        lcd->setCursor(0, 0);
        lcd->write(CHAR_ARROW_UP);
    }
    
    lcd->setCursor(1, 0);
    if (selectedIndex > 0) {
        lcd->print(menuItems[selectedIndex - 1]);
    }
    
    lcd->setCursor(0, 1);
    lcd->print("> ");
    lcd->print(menuItems[selectedIndex]);
    
    if (selectedIndex < menuCount - 1) {
        lcd->setCursor(15, 1);
        lcd->write(CHAR_ARROW_DOWN);
    }
}

void LCDDisplay::showSupplyConfig(const SupplyInfo_t& supply, int configItem) {
    clear();
    
    const char* configItems[] = {
        "Name",
        "Unit Weight",
        "Low Thresh",
        "Reorder Thresh",
        "Current Stock",
        "Enabled"
    };
    
    int itemCount = 6;
    if (configItem < 0) configItem = 0;
    if (configItem >= itemCount) configItem = itemCount - 1;
    
    char buffer[16];
    
    printRow("Config:", 0);
    lcd->setCursor(8, 0);
    lcd->print(configItems[configItem]);
    
    lcd->setCursor(0, 1);
    lcd->print("> ");
    
    switch (configItem) {
        case 0:
            lcd->print(supply.name);
            break;
        case 1:
            dtostrf(supply.unitWeight, 6, 2, buffer);
            lcd->print(buffer);
            lcd->print("g");
            break;
        case 2:
            dtostrf(supply.lowThreshold, 6, 2, buffer);
            lcd->print(buffer);
            lcd->print("g");
            break;
        case 3:
            dtostrf(supply.reorderThreshold, 6, 2, buffer);
            lcd->print(buffer);
            lcd->print("g");
            break;
        case 4:
            dtostrf(supply.currentStock, 6, 2, buffer);
            lcd->print(buffer);
            lcd->print("g");
            break;
        case 5:
            lcd->print(supply.enabled ? "YES" : "NO");
            break;
    }
}

void LCDDisplay::showCardConfig(const AdminCard_t& card, int configItem) {
    clear();
    
    const char* configItems[] = {
        "Name",
        "Active",
        "Valid From",
        "Valid Until",
        "Super Admin"
    };
    
    int itemCount = 5;
    if (configItem < 0) configItem = 0;
    if (configItem >= itemCount) configItem = itemCount - 1;
    
    char buffer[16];
    
    printRow("Card Config:", 0);
    lcd->setCursor(12, 0);
    lcd->print(configItems[configItem]);
    
    lcd->setCursor(0, 1);
    lcd->print("> ");
    
    switch (configItem) {
        case 0:
            lcd->print(card.name);
            break;
        case 1:
            lcd->print(card.isActive ? "Active" : "Inactive");
            break;
        case 2:
            snprintf(buffer, sizeof(buffer), "%02d/%02d/%04d",
                     card.validFrom.month, card.validFrom.day, card.validFrom.year);
            lcd->print(buffer);
            break;
        case 3:
            snprintf(buffer, sizeof(buffer), "%02d/%02d/%04d",
                     card.validUntil.month, card.validUntil.day, card.validUntil.year);
            lcd->print(buffer);
            break;
        case 4:
            lcd->print(card.isSuperAdmin ? "YES" : "NO");
            break;
    }
}

void LCDDisplay::showThresholdConfig(const char* itemName, float currentValue) {
    char buffer[16];
    
    clear();
    printRow(itemName, 0);
    
    lcd->setCursor(0, 1);
    lcd->print("> ");
    dtostrf(currentValue, 6, 2, buffer);
    lcd->print(buffer);
    lcd->print("g");
}

void LCDDisplay::showLowStockAlert(const char* supplyName, float currentStock) {
    char buffer[16];
    
    clear();
    lcd->write(CHAR_CROSS);
    printRow(" LOW STOCK!", 0);
    
    lcd->setCursor(0, 1);
    lcd->print(supplyName);
    lcd->setCursor(10, 1);
    dtostrf(currentStock, 5, 1, buffer);
    lcd->print(buffer);
    lcd->print("g");
}

void LCDDisplay::showReorderAlert(const char* supplyName, float currentStock) {
    char buffer[16];
    
    clear();
    lcd->write(CHAR_WIFI);
    printRow(" REORDER NEEDED", 0);
    
    lcd->setCursor(0, 1);
    lcd->print(supplyName);
    lcd->setCursor(10, 1);
    dtostrf(currentStock, 5, 1, buffer);
    lcd->print(buffer);
    lcd->print("g");
}

void LCDDisplay::showStockInfo(const char* supplyName, float currentStock, float threshold) {
    char buffer[16];
    
    clear();
    printRow(supplyName, 0);
    
    lcd->setCursor(0, 1);
    lcd->print("Stock:");
    dtostrf(currentStock, 5, 1, buffer);
    lcd->print(buffer);
    lcd->print("/");
    dtostrf(threshold, 4, 0, buffer);
    lcd->print(buffer);
}

void LCDDisplay::showEditValue(const char* label, float value) {
    char buffer[16];
    
    clear();
    printRow(label, 0);
    
    lcd->setCursor(4, 1);
    dtostrf(value, 7, 2, buffer);
    lcd->print(buffer);
    lcd->print("g");
}

void LCDDisplay::showEditDate(const char* label, const DateTime_t& date) {
    char buffer[16];
    
    clear();
    printRow(label, 0);
    
    snprintf(buffer, sizeof(buffer), "%04d-%02d-%02d",
             date.year, date.month, date.day);
    printCentered(buffer, 1);
}

void LCDDisplay::showLockedScreen(const char* reason) {
    clear();
    
    printCentered("SYSTEM LOCKED", 0);
    
    char line2[17];
    line2[0] = '\0';
    
    if (reason != NULL && strlen(reason) > 0) {
        strncpy(line2, reason, 15);
        line2[15] = '\0';
    } else {
        strcpy(line2, "Hold 5s to reset");
    }
    
    printCentered(line2, 1);
}

void LCDDisplay::showUnlockingProgress(int progress) {
    clear();
    
    printCentered("Unlocking...", 0);
    
    int barWidth = 14;
    int filledWidth = (progress * barWidth) / 100;
    
    lcd->setCursor(0, 1);
    lcd->print("[");
    for (int i = 0; i < filledWidth; i++) {
        lcd->print("=");
    }
    for (int i = filledWidth; i < barWidth; i++) {
        lcd->print(" ");
    }
    lcd->print("]");
}
