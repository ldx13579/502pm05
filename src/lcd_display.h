#ifndef LCD_DISPLAY_H
#define LCD_DISPLAY_H

#include <Arduino.h>
#include <LiquidCrystal.h>
#include "config.h"

class LCDDisplay {
public:
    LCDDisplay();
    ~LCDDisplay();
    
    bool begin();
    void clear();
    
    // 基础显示函数
    void printCentered(const char* text, byte row);
    void printRow(const char* text, byte row, byte col = 0);
    void printTwoLines(const char* line1, const char* line2);
    
    // 状态显示
    void showIdleScreen();
    void showWaitingForCard();
    void showAuthSuccess(const char* adminName);
    void showAuthFailed();
    void showCardExpired();
    void showCardDeactivated();
    
    // 菜单显示
    void showSupplyMenu(int selectedIndex);
    void showSelectedSupply(const char* supplyName);
    
    // 配置菜单显示
    void showConfigMenu(int selectedIndex);
    void showSupplyConfig(const SupplyInfo_t& supply, int configItem);
    void showCardConfig(const AdminCard_t& card, int configItem);
    void showThresholdConfig(const char* itemName, float currentValue);
    
    // 库存提醒
    void showLowStockAlert(const char* supplyName, float currentStock);
    void showReorderAlert(const char* supplyName, float currentStock);
    void showStockInfo(const char* supplyName, float currentStock, float threshold);
    
    // 称重显示
    void showWeight(float weight, const char* message);
    void showWeightBefore(float weight);
    void showWeightAfter(float weight);
    void showWeightTaken(float weight);
    
    // 系统状态
    void showLogging();
    void showSyncing();
    void showSyncSuccess();
    void showSyncFailed();
    void showError(const char* errorMsg);
    
    // 锁定状态
    void showLockedScreen(const char* reason);
    void showUnlockingProgress(int progress);
    
    // 编辑模式
    void showEditValue(const char* label, float value);
    void showEditDate(const char* label, const DateTime_t& date);
    
    // 自定义字符
    void createCustomChars();
    
private:
    LiquidCrystal* lcd;
    
    // 自定义字符索引
    enum CustomChars {
        CHAR_ARROW_UP = 0,
        CHAR_ARROW_DOWN = 1,
        CHAR_CHECK = 2,
        CHAR_CROSS = 3,
        CHAR_WIFI = 4,
        CHAR_SD = 5
    };
};

#endif // LCD_DISPLAY_H
