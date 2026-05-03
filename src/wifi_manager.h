#ifndef WIFI_MANAGER_H
#define WIFI_MANAGER_H

#include <Arduino.h>
#include <SoftwareSerial.h>
#include "config.h"
#include "sd_logger.h"

class WiFiManager {
public:
    WiFiManager();
    ~WiFiManager();
    
    bool begin();
    
    // WiFi连接
    bool connect(const char* ssid, const char* password);
    bool disconnect();
    bool isConnected();
    bool checkConnection();
    
    // HTTP请求
    bool httpPost(const char* host, int port, const char* path, 
                  const char* contentType, const char* body);
    
    // 同步数据到服务器
    bool syncUnsyncedRecords(SDLogger& logger);
    
    // 调试
    void sendATCommand(const char* cmd);
    String waitForResponse(const char* expected1 = NULL, 
                           const char* expected2 = NULL,
                           unsigned long timeout = 5000);
    
    // 设置
    void setServerConfig(const char* host, int port, const char* path);
    
private:
    SoftwareSerial* espSerial;
    bool wifiConnected;
    char serverHost[64];
    int serverPort;
    char serverPath[128];
    
    // 辅助函数
    bool sendATAndWait(const char* cmd, const char* expectedResponse, 
                       unsigned long timeout = 2000);
    bool sendATAndWaitMulti(const char* cmd, 
                            const char* expected1, const char* expected2,
                            unsigned long timeout = 2000);
    
    void flushInput();
    String readLine(unsigned long timeout = 1000);
    
    // 构建JSON请求体
    void buildJsonPayload(const LogRecord_t& record, String& output);
    
    // URL编码
    void urlEncode(const String& input, String& output);
};

#endif // WIFI_MANAGER_H
