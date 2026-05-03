#ifndef SD_LOGGER_H
#define SD_LOGGER_H

#include <Arduino.h>
#include <SPI.h>
#include <SD.h>
#include "config.h"

class SDLogger {
public:
    SDLogger();
    ~SDLogger();
    
    bool begin();
    bool isCardPresent();
    
    // 写入日志记录
    bool writeLog(const LogRecord_t& record);
    
    // 读取未同步的记录（用于WiFi上传）
    int getUnsyncedCount();
    bool readUnsyncedRecord(int index, LogRecord_t& record);
    
    // 标记记录为已同步
    bool markAsSynced(int index);
    
    // 格式化日志文件（清空所有记录）
    bool formatLog();
    
    // 获取总记录数
    int getTotalRecords();
    
    // 调试：打印所有日志
    void dumpAllLogs();
    
private:
    bool cardInitialized;
    File logFile;
    
    // 辅助函数
    bool openLogFile(bool write = false);
    void closeLogFile();
    
    bool seekToRecord(int index);
    bool parseLogLine(const String& line, LogRecord_t& record);
    
    void serializeRecord(const LogRecord_t& record, String& output);
    void getTimestamp(char* buffer, int bufferSize);
    
    // 简单的RTC时间模拟（实际项目应使用DS3231等RTC模块）
    // 这里使用millis()模拟，实际项目需要替换
    unsigned long epochOffset; // 用于计算实际时间
};

#endif // SD_LOGGER_H
