#include "rfid_manager.h"

RFIDManager::RFIDManager() {
    mfrc522 = new MFRC522(RFID_SS_PIN, RFID_RST_PIN);
}

RFIDManager::~RFIDManager() {
    delete mfrc522;
}

bool RFIDManager::begin() {
    SPI.begin();
    mfrc522->PCD_Init();
    Serial.println(F("MFRC522 RFID Reader initialized"));
    return true;
}

bool RFIDManager::isCardPresent() {
    return mfrc522->PICC_IsNewCardPresent();
}

bool RFIDManager::readCardUID(byte* uidBuffer, byte bufferSize) {
    if (!mfrc522->PICC_ReadCardSerial()) {
        return false;
    }
    
    if (bufferSize < mfrc522->uid.size) {
        return false;
    }
    
    memcpy(uidBuffer, mfrc522->uid.uidByte, mfrc522->uid.size);
    return true;
}

bool RFIDManager::compareUID(const byte* uid1, const byte* uid2, byte uidSize) {
    for (byte i = 0; i < uidSize; i++) {
        if (uid1[i] != uid2[i]) {
            return false;
        }
    }
    return true;
}

bool RFIDManager::authenticateCard(const byte* uid) {
    for (int i = 0; i < g_adminCardCount; i++) {
        if (compareUID(uid, g_adminCards[i].uid, 4)) {
            if (!g_adminCards[i].isActive) {
                Serial.println(F("Authentication failed: Card deactivated"));
                return false;
            }
            Serial.print(F("Card found: "));
            Serial.println(g_adminCards[i].name);
            return true;
        }
    }
    Serial.println(F("Authentication failed: Unknown card"));
    return false;
}

int RFIDManager::getCardIndexByUID(const byte* uid) {
    for (int i = 0; i < g_adminCardCount; i++) {
        if (compareUID(uid, g_adminCards[i].uid, 4)) {
            return i;
        }
    }
    return -1;
}

const char* RFIDManager::getAdminName(const byte* uid) {
    for (int i = 0; i < g_adminCardCount; i++) {
        if (compareUID(uid, g_adminCards[i].uid, 4)) {
            return g_adminCards[i].name;
        }
    }
    return "Unknown";
}

void RFIDManager::haltCard() {
    mfrc522->PICC_HaltA();
    mfrc522->PCD_StopCrypto1();
}

void RFIDManager::dumpUIDToSerial(const byte* uid, byte uidSize) {
    Serial.print(F("Card UID: "));
    for (byte i = 0; i < uidSize; i++) {
        if (uid[i] < 0x10) Serial.print(F("0"));
        Serial.print(uid[i], HEX);
        if (i < uidSize - 1) Serial.print(F(":"));
    }
    Serial.println();
}
