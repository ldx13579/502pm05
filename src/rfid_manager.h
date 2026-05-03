#ifndef RFID_MANAGER_H
#define RFID_MANAGER_H

#include <Arduino.h>
#include <SPI.h>
#include <MFRC522.h>
#include "config.h"

class RFIDManager {
public:
    RFIDManager();
    ~RFIDManager();
    
    bool begin();
    bool isCardPresent();
    bool readCardUID(byte* uidBuffer, byte bufferSize);
    bool authenticateCard(const byte* uid);
    const char* getAdminName(const byte* uid);
    int getCardIndexByUID(const byte* uid);
    
    void haltCard();
    void dumpUIDToSerial(const byte* uid, byte uidSize = 4);
    bool compareUID(const byte* uid1, const byte* uid2, byte uidSize = 4);
    
private:
    MFRC522* mfrc522;
};

#endif // RFID_MANAGER_H
