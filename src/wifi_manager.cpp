#include "wifi_manager.h"

WiFiManager::WiFiManager() {
    espSerial = new SoftwareSerial(WIFI_RX, WIFI_TX);
    wifiConnected = false;
    serverPort = 80;
    strcpy(serverHost, "");
    strcpy(serverPath, "/");
}

WiFiManager::~WiFiManager() {
    delete espSerial;
}

bool WiFiManager::begin() {
    espSerial->begin(WIFI_BAUD);
    Serial.println(F("ESP8266 WiFi module initializing..."));
    
    delay(1000);
    
    if (!sendATAndWait("AT", "OK", 2000)) {
        Serial.println(F("ESP8266 not responding!"));
        return false;
    }
    
    sendATAndWait("AT+CWMODE=1", "OK", 1000);
    
    sendATAndWait("AT+CIPMUX=0", "OK", 1000);
    
    Serial.println(F("ESP8266 initialized"));
    return true;
}

void WiFiManager::flushInput() {
    while (espSerial->available()) {
        espSerial->read();
    }
}

String WiFiManager::readLine(unsigned long timeout) {
    String line = "";
    unsigned long startTime = millis();
    
    while (millis() - startTime < timeout) {
        if (espSerial->available()) {
            char c = espSerial->read();
            if (c == '\n') {
                break;
            }
            if (c != '\r') {
                line += c;
            }
        }
    }
    return line;
}

void WiFiManager::sendATCommand(const char* cmd) {
    flushInput();
    espSerial->println(cmd);
    Serial.print(F("AT> "));
    Serial.println(cmd);
}

String WiFiManager::waitForResponse(const char* expected1, const char* expected2, 
                                     unsigned long timeout) {
    String response = "";
    unsigned long startTime = millis();
    
    while (millis() - startTime < timeout) {
        if (espSerial->available()) {
            String line = readLine(100);
            if (line.length() > 0) {
                Serial.print(F("ESP< "));
                Serial.println(line);
                response += line + "\n";
                
                if (expected1 && line.indexOf(expected1) != -1) {
                    return response;
                }
                if (expected2 && line.indexOf(expected2) != -1) {
                    return response;
                }
            }
        }
    }
    return response;
}

bool WiFiManager::sendATAndWait(const char* cmd, const char* expectedResponse, 
                                 unsigned long timeout) {
    sendATCommand(cmd);
    String response = waitForResponse(expectedResponse, NULL, timeout);
    return response.indexOf(expectedResponse) != -1;
}

bool WiFiManager::sendATAndWaitMulti(const char* cmd, 
                                      const char* expected1, const char* expected2,
                                      unsigned long timeout) {
    sendATCommand(cmd);
    String response = waitForResponse(expected1, expected2, timeout);
    return (response.indexOf(expected1) != -1) || 
           (expected2 && response.indexOf(expected2) != -1);
}

bool WiFiManager::connect(const char* ssid, const char* password) {
    Serial.print(F("Connecting to WiFi: "));
    Serial.println(ssid);
    
    String cmd = "AT+CWJAP=\"";
    cmd += ssid;
    cmd += "\",\"";
    cmd += password;
    cmd += "\"";
    
    bool success = sendATAndWaitMulti(cmd.c_str(), "OK", "FAIL", 15000);
    
    if (success) {
        Serial.println(F("WiFi connected!"));
        wifiConnected = true;
        
        sendATAndWait("AT+CIFSR", "OK", 5000);
        
        return true;
    } else {
        Serial.println(F("WiFi connection failed!"));
        wifiConnected = false;
        return false;
    }
}

bool WiFiManager::disconnect() {
    if (sendATAndWait("AT+CWQAP", "OK", 2000)) {
        wifiConnected = false;
        return true;
    }
    return false;
}

bool WiFiManager::isConnected() {
    return wifiConnected;
}

bool WiFiManager::checkConnection() {
    String response = waitForResponse("OK", "FAIL", 500);
    
    if (sendATAndWait("AT+CWJAP?", "OK", 1000)) {
        response = waitForResponse("+CWJAP:", "No AP", 2000);
        if (response.indexOf("No AP") != -1) {
            wifiConnected = false;
            return false;
        }
        if (response.indexOf("+CWJAP:") != -1) {
            wifiConnected = true;
            return true;
        }
    }
    return wifiConnected;
}

void WiFiManager::setServerConfig(const char* host, int port, const char* path) {
    strncpy(serverHost, host, sizeof(serverHost) - 1);
    serverPort = port;
    strncpy(serverPath, path, sizeof(serverPath) - 1);
}

void WiFiManager::urlEncode(const String& input, String& output) {
    output = "";
    char hex[] = "0123456789ABCDEF";
    
    for (int i = 0; i < input.length(); i++) {
        char c = input[i];
        if (isalnum(c) || c == '-' || c == '_' || c == '.' || c == '~') {
            output += c;
        } else if (c == ' ') {
            output += '+';
        } else {
            output += '%';
            output += hex[(c >> 4) & 0x0F];
            output += hex[c & 0x0F];
        }
    }
}

void WiFiManager::buildJsonPayload(const LogRecord_t& record, String& output) {
    char uidStr[12];
    snprintf(uidStr, sizeof(uidStr), "%02X%02X%02X%02X",
             record.adminId[0], record.adminId[1],
             record.adminId[2], record.adminId[3]);
    
    output = "{";
    output += "\"timestamp\":\"" + String(record.timestamp) + "\",";
    output += "\"admin_id\":\"" + String(uidStr) + "\",";
    output += "\"supply_type\":" + String((int)record.supplyType) + ",";
    output += "\"supply_name\":\"" + String(g_supplies[record.supplyType].name) + "\",";
    output += "\"weight_before\":" + String(record.weightBefore, 2) + ",";
    output += "\"weight_after\":" + String(record.weightAfter, 2) + ",";
    output += "\"weight_taken\":" + String(record.weightTaken, 2);
    output += "}";
}

bool WiFiManager::httpPost(const char* host, int port, const char* path, 
                           const char* contentType, const char* body) {
    String cipStart = "AT+CIPSTART=\"TCP\",\"";
    cipStart += host;
    cipStart += "\",";
    cipStart += port;
    
    if (!sendATAndWait(cipStart.c_str(), "CONNECT", 10000)) {
        Serial.println(F("Failed to connect to server"));
        return false;
    }
    
    String request = "POST ";
    request += path;
    request += " HTTP/1.1\r\n";
    request += "Host: ";
    request += host;
    request += "\r\n";
    request += "Content-Type: ";
    request += contentType;
    request += "\r\n";
    request += "Content-Length: ";
    request += String(strlen(body));
    request += "\r\n";
    request += "Connection: close\r\n";
    request += "\r\n";
    request += body;
    
    int totalLength = request.length();
    
    String cipSend = "AT+CIPSEND=";
    cipSend += totalLength;
    
    if (!sendATAndWait(cipSend.c_str(), ">", 5000)) {
        Serial.println(F("Failed to prepare send"));
        sendATAndWait("AT+CIPCLOSE", "OK", 2000);
        return false;
    }
    
    flushInput();
    espSerial->print(request);
    
    Serial.print(F("HTTP Request: "));
    Serial.println(request);
    
    String response = waitForResponse("200 OK", "ERROR", 15000);
    
    sendATAndWait("AT+CIPCLOSE", "OK", 2000);
    
    if (response.indexOf("200 OK") != -1 || 
        response.indexOf("201 Created") != -1) {
        Serial.println(F("HTTP POST successful"));
        return true;
    }
    
    Serial.println(F("HTTP POST failed"));
    return false;
}

bool WiFiManager::syncUnsyncedRecords(SDLogger& logger) {
    if (!checkConnection()) {
        Serial.println(F("WiFi not connected, cannot sync"));
        return false;
    }
    
    int unsyncedCount = logger.getUnsyncedCount();
    Serial.print(F("Unsynced records: "));
    Serial.println(unsyncedCount);
    
    if (unsyncedCount == 0) {
        return true;
    }
    
    int syncedCount = 0;
    
    for (int i = 0; i < unsyncedCount; i++) {
        LogRecord_t record;
        if (!logger.readUnsyncedRecord(0, record)) {
            continue;
        }
        
        String jsonBody;
        buildJsonPayload(record, jsonBody);
        
        Serial.print(F("Syncing record: "));
        Serial.println(jsonBody);
        
        if (httpPost(serverHost, serverPort, serverPath, 
                     "application/json", jsonBody.c_str())) {
            if (logger.markAsSynced(0)) {
                syncedCount++;
                Serial.println(F("Record synced successfully"));
            }
        } else {
            Serial.println(F("Failed to sync record, will retry later"));
        }
        
        delay(500);
    }
    
    Serial.print(F("Synced "));
    Serial.print(syncedCount);
    Serial.print(F("/"));
    Serial.println(unsyncedCount);
    
    return syncedCount > 0;
}
