#include "sd_logger.h"

SDLogger::SDLogger() {
    cardInitialized = false;
    epochOffset = 0;
}

SDLogger::~SDLogger() {
    closeLogFile();
}

bool SDLogger::begin() {
    Serial.print(F("Initializing SD card... "));
    
    if (!SD.begin(SD_CS_PIN)) {
        Serial.println(F("FAILED!"));
        cardInitialized = false;
        return false;
    }
    
    Serial.println(F("OK"));
    cardInitialized = true;
    
    if (!SD.exists(LOG_FILE_NAME)) {
        File file = SD.open(LOG_FILE_NAME, FILE_WRITE);
        if (file) {
            file.println(F("timestamp,admin_id,supply_type,weight_before,weight_after,weight_taken,synced"));
            file.close();
            Serial.println(F("Log file created with header"));
        }
    }
    
    return true;
}

bool SDLogger::isCardPresent() {
    return cardInitialized;
}

bool SDLogger::openLogFile(bool write) {
    if (!cardInitialized) return false;
    
    closeLogFile();
    
    if (write) {
        logFile = SD.open(LOG_FILE_NAME, FILE_WRITE);
    } else {
        logFile = SD.open(LOG_FILE_NAME, FILE_READ);
    }
    
    return logFile;
}

void SDLogger::closeLogFile() {
    if (logFile) {
        logFile.close();
    }
}

void SDLogger::getTimestamp(char* buffer, int bufferSize) {
    unsigned long currentMs = millis() + epochOffset;
    unsigned long seconds = currentMs / 1000;
    unsigned long minutes = seconds / 60;
    unsigned long hours = minutes / 60;
    unsigned long days = hours / 24;
    
    hours = hours % 24;
    minutes = minutes % 60;
    seconds = seconds % 60;
    
    int year = 2026;
    int month = 1;
    int day = 1 + days;
    
    while (day > 31) {
        if (month == 2) {
            if ((year % 4 == 0 && year % 100 != 0) || (year % 400 == 0)) {
                if (day > 29) { day -= 29; month++; }
                else break;
            } else {
                if (day > 28) { day -= 28; month++; }
                else break;
            }
        } else if (month == 4 || month == 6 || month == 9 || month == 11) {
            if (day > 30) { day -= 30; month++; }
            else break;
        } else {
            if (day > 31) { day -= 31; month++; }
            else break;
        }
        if (month > 12) { month = 1; year++; }
    }
    
    snprintf(buffer, bufferSize, "%04d-%02d-%02d %02lu:%02lu:%02lu",
             year, month, (int)day, hours, minutes, seconds);
}

void SDLogger::serializeRecord(const LogRecord_t& record, String& output) {
    char uidStr[12];
    snprintf(uidStr, sizeof(uidStr), "%02X%02X%02X%02X",
             record.adminId[0], record.adminId[1],
             record.adminId[2], record.adminId[3]);
    
    char line[128];
    snprintf(line, sizeof(line), "%s,%s,%d,%.2f,%.2f,%.2f,%d",
             record.timestamp,
             uidStr,
             (int)record.supplyType,
             record.weightBefore,
             record.weightAfter,
             record.weightTaken,
             record.isSynced ? 1 : 0);
    
    output = line;
}

bool SDLogger::parseLogLine(const String& line, LogRecord_t& record) {
    if (line.length() < 10) return false;
    if (line.startsWith("timestamp")) return false;
    
    int pos = 0;
    int nextPos;
    
    nextPos = line.indexOf(',', pos);
    if (nextPos == -1) return false;
    String timestamp = line.substring(pos, nextPos);
    timestamp.toCharArray(record.timestamp, sizeof(record.timestamp));
    pos = nextPos + 1;
    
    nextPos = line.indexOf(',', pos);
    if (nextPos == -1) return false;
    String uidStr = line.substring(pos, nextPos);
    for (int i = 0; i < 4; i++) {
        String byteStr = uidStr.substring(i * 2, i * 2 + 2);
        record.adminId[i] = (byte)strtol(byteStr.c_str(), NULL, 16);
    }
    pos = nextPos + 1;
    
    nextPos = line.indexOf(',', pos);
    if (nextPos == -1) return false;
    record.supplyType = (SupplyType_t)line.substring(pos, nextPos).toInt();
    pos = nextPos + 1;
    
    nextPos = line.indexOf(',', pos);
    if (nextPos == -1) return false;
    record.weightBefore = line.substring(pos, nextPos).toFloat();
    pos = nextPos + 1;
    
    nextPos = line.indexOf(',', pos);
    if (nextPos == -1) return false;
    record.weightAfter = line.substring(pos, nextPos).toFloat();
    pos = nextPos + 1;
    
    nextPos = line.indexOf(',', pos);
    if (nextPos == -1) return false;
    record.weightTaken = line.substring(pos, nextPos).toFloat();
    pos = nextPos + 1;
    
    record.isSynced = (line.substring(pos).toInt() == 1);
    
    return true;
}

bool SDLogger::writeLog(const LogRecord_t& record) {
    if (!cardInitialized) return false;
    
    LogRecord_t recordToWrite = record;
    
    if (strlen(record.timestamp) == 0) {
        getTimestamp(recordToWrite.timestamp, sizeof(recordToWrite.timestamp));
    }
    
    if (!openLogFile(true)) {
        Serial.println(F("Failed to open log file for writing"));
        return false;
    }
    
    String line;
    serializeRecord(recordToWrite, line);
    
    logFile.println(line);
    logFile.close();
    
    Serial.print(F("Log written: "));
    Serial.println(line);
    
    return true;
}

int SDLogger::getTotalRecords() {
    if (!cardInitialized) return 0;
    
    if (!openLogFile(false)) return 0;
    
    int count = 0;
    while (logFile.available()) {
        String line = logFile.readStringUntil('\n');
        if (line.length() > 0 && !line.startsWith("timestamp")) {
            count++;
        }
    }
    
    closeLogFile();
    return count;
}

int SDLogger::getUnsyncedCount() {
    if (!cardInitialized) return 0;
    
    if (!openLogFile(false)) return 0;
    
    int count = 0;
    while (logFile.available()) {
        String line = logFile.readStringUntil('\n');
        LogRecord_t record;
        if (parseLogLine(line, record) && !record.isSynced) {
            count++;
        }
    }
    
    closeLogFile();
    return count;
}

bool SDLogger::readUnsyncedRecord(int index, LogRecord_t& record) {
    if (!cardInitialized) return false;
    
    if (!openLogFile(false)) return false;
    
    int currentIndex = 0;
    while (logFile.available()) {
        String line = logFile.readStringUntil('\n');
        LogRecord_t tempRecord;
        
        if (parseLogLine(line, tempRecord) && !tempRecord.isSynced) {
            if (currentIndex == index) {
                record = tempRecord;
                closeLogFile();
                return true;
            }
            currentIndex++;
        }
    }
    
    closeLogFile();
    return false;
}

bool SDLogger::markAsSynced(int unsyncedIndex) {
    if (!cardInitialized) return false;
    
    String tempFileName = "temp.log";
    if (SD.exists(tempFileName)) {
        SD.remove(tempFileName);
    }
    
    File tempFile = SD.open(tempFileName, FILE_WRITE);
    if (!tempFile) {
        Serial.println(F("Failed to create temp file"));
        return false;
    }
    
    if (!openLogFile(false)) {
        tempFile.close();
        SD.remove(tempFileName);
        return false;
    }
    
    int currentUnsyncedIndex = 0;
    bool headerWritten = false;
    
    while (logFile.available()) {
        String line = logFile.readStringUntil('\n');
        line.trim();
        
        if (line.length() == 0) continue;
        
        LogRecord_t record;
        
        if (line.startsWith("timestamp")) {
            tempFile.println(line);
            headerWritten = true;
            continue;
        }
        
        if (parseLogLine(line, record)) {
            if (!record.isSynced) {
                if (currentUnsyncedIndex == unsyncedIndex) {
                    record.isSynced = true;
                }
                currentUnsyncedIndex++;
            }
            
            String updatedLine;
            serializeRecord(record, updatedLine);
            tempFile.println(updatedLine);
        } else {
            tempFile.println(line);
        }
    }
    
    closeLogFile();
    tempFile.close();
    
    SD.remove(LOG_FILE_NAME);
    
    if (SD.rename(tempFileName, LOG_FILE_NAME)) {
        Serial.println(F("Record marked as synced"));
        return true;
    } else {
        Serial.println(F("Failed to rename temp file"));
        return false;
    }
}

bool SDLogger::formatLog() {
    if (!cardInitialized) return false;
    
    if (SD.exists(LOG_FILE_NAME)) {
        SD.remove(LOG_FILE_NAME);
    }
    
    File file = SD.open(LOG_FILE_NAME, FILE_WRITE);
    if (!file) return false;
    
    file.println(F("timestamp,admin_id,supply_type,weight_before,weight_after,weight_taken,synced"));
    file.close();
    
    Serial.println(F("Log file formatted"));
    return true;
}

void SDLogger::dumpAllLogs() {
    if (!cardInitialized) {
        Serial.println(F("SD card not initialized"));
        return;
    }
    
    if (!openLogFile(false)) {
        Serial.println(F("Cannot open log file"));
        return;
    }
    
    Serial.println(F("=== Log Contents ==="));
    while (logFile.available()) {
        Serial.write(logFile.read());
    }
    Serial.println(F("=== End of Log ==="));
    
    closeLogFile();
}
