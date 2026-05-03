#ifndef CONFIG_H
#define CONFIG_H

#include <Arduino.h>

// ========== RFID MFRC522 引脚定义 ==========
#define RFID_SS_PIN     10
#define RFID_RST_PIN    9

// ========== LCD 1602 引脚定义 ==========
#define LCD_RS          8
#define LCD_EN          7
#define LCD_D4          6
#define LCD_D5          5
#define LCD_D6          4
#define LCD_D7          3
#define LCD_COLS        16
#define LCD_ROWS        2

// ========== 旋转编码器 引脚定义 ==========
#define ENC_CLK         A0
#define ENC_DT          A1
#define ENC_SW          A2

// ========== HX711 称重模块 引脚定义 ==========
#define HX711_DOUT      A3
#define HX711_SCK       A4

// ========== SD卡模块 引脚定义 (SPI) ==========
#define SD_CS_PIN       2

// ========== WiFi 模块 (ESP8266 通过SoftwareSerial) ==========
// 注意: Arduino Nano 只有一个硬件串口，使用软串口连接ESP8266
#define WIFI_RX         11  // 连接 ESP8266 TX
#define WIFI_TX         12  // 连接 ESP8266 RX
#define WIFI_BAUD       9600

// ========== 系统配置 ==========
#define MAX_ADMIN_COUNT     5
#define MAX_SUPPLIES_COUNT  10
#define LOG_FILE_NAME       "consumables.log"
#define SYNC_INTERVAL_MS    60000  // 1分钟检查一次WiFi同步

// ========== 称重校准 ==========
// 校准值：需要实际称重校准，这里是示例值
// 方法：放置已知重量物品，调整此值使读数匹配
#define HX711_CALIBRATION_FACTOR  451.0f

// ========== WiFi 和服务器配置 ==========
#define WIFI_SSID       "YOUR_WIFI_SSID"
#define WIFI_PASSWORD   "YOUR_WIFI_PASSWORD"
#define SERVER_HOST     "your-server.com"
#define SERVER_PORT     80
#define SERVER_PATH     "/api/consumables/log"

// ========== 耗材类型定义 ==========
typedef enum {
    SUPPLY_CENTRIFUGE_TUBE = 0,
    SUPPLY_REAGENT_BOTTLE,
    SUPPLY_GLOVES,
    SUPPLY_PIPETTE_TIPS,
    SUPPLY_PETRI_DISH,
    SUPPLY_FILTER_PAPER,
    SUPPLY_ALCOHOL_WIPES,
    SUPPLY_SYRINGE,
    SUPPLY_NEEDLE,
    SUPPLY_OTHER
} SupplyType_t;

// ========== 耗材信息结构 ==========
typedef struct {
    SupplyType_t type;
    const char* name;
    float unitWeight;   // 单个物品重量(g)，用于计数
    float lowThreshold; // 低库存阈值(g)
} SupplyInfo_t;

// ========== 日志记录结构 ==========
typedef struct {
    char timestamp[20];     // YYYY-MM-DD HH:MM:SS
    byte adminId[4];        // RFID卡ID
    SupplyType_t supplyType;
    float weightBefore;
    float weightAfter;
    float weightTaken;
    bool isSynced;
} LogRecord_t;

// ========== 管理员RFID卡ID结构 ==========
typedef struct {
    byte uid[4];
    const char* name;
} AdminCard_t;

// ========== 系统状态枚举 ==========
typedef enum {
    STATE_IDLE = 0,           // 待机，等待刷卡
    STATE_AUTHENTICATING,     // 正在验证RFID
    STATE_MENU_SELECT,        // 菜单选择耗材
    STATE_WEIGH_BEFORE,       // 测量取用前重量
    STATE_WEIGH_AFTER,        // 测量取用后重量
    STATE_LOGGING,            // 记录日志
    STATE_SYNCING,            // 同步数据到服务器
    STATE_ERROR               // 错误状态
} SystemState_t;

// ========== 全局耗材列表 (在config.cpp中定义) ==========
extern const SupplyInfo_t g_supplies[];
extern const int g_supplyCount;

// ========== 全局管理员卡列表 (在config.cpp中定义) ==========
extern const AdminCard_t g_adminCards[];
extern const int g_adminCardCount;

#endif // CONFIG_H
