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
