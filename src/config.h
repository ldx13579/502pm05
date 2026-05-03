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

// ========== 蜂鸣器 引脚定义 ==========
#define BUZZER_PIN      13

// ========== SD卡模块 引脚定义 (SPI) ==========
#define SD_CS_PIN       2

// ========== WiFi 模块 (ESP8266 通过SoftwareSerial) ==========
#define WIFI_RX         11
#define WIFI_TX         12
#define WIFI_BAUD       9600

// ========== 系统配置 ==========
#define MAX_ADMIN_COUNT         10
#define MAX_SUPPLIES_COUNT      15
#define MAX_NAME_LENGTH         20
#define LOG_FILE_NAME           "consumables.log"
#define CONFIG_FILE_NAME        "config.ini"
#define USAGE_FILE_NAME         "usage.dat"
#define SYNC_INTERVAL_MS        60000

// ========== 异常检测配置 ==========
#define ANOMALY_MAX_OPERATIONS   3
#define ANOMALY_TIME_WINDOW_MS   30000
#define ANOMALY_WEIGHT_MULTIPLE  3.0f
#define ANOMALY_MIN_WEIGHT_G     50.0f
#define LOCK_RESET_DURATION_MS   5000

// ========== 预警通知配置 ==========
#define ALERT_API_PATH           "/api/consumables/alert"
#define ALERT_TYPE_LOW_STOCK     1
#define ALERT_TYPE_ANOMALY       2
#define ALERT_TYPE_REORDER       3

// ========== 日期时间结构 ==========
typedef struct {
    int year;
    int month;
    int day;
    int hour;
    int minute;
    int second;
} DateTime_t;

// ========== 称重校准 ==========
#define HX711_CALIBRATION_FACTOR  451.0f

// ========== WiFi 和服务器配置 ==========
#define WIFI_SSID       "YOUR_WIFI_SSID"
#define WIFI_PASSWORD   "YOUR_WIFI_PASSWORD"
#define SERVER_HOST     "your-server.com"
#define SERVER_PORT     80
#define SERVER_PATH     "/api/consumables/log"

// ========== 耗材信息结构 ==========
typedef struct {
    byte type;
    char name[MAX_NAME_LENGTH];
    float unitWeight;
    float lowThreshold;
    float currentStock;
    float reorderThreshold;
    bool enabled;
    float maxTakeWeight;
    float anomalyThreshold;
} SupplyInfo_t;

// ========== 日志记录结构 ==========
typedef struct {
    char timestamp[20];
    byte adminId[4];
    byte supplyType;
    float weightBefore;
    float weightAfter;
    float weightTaken;
    bool isSynced;
} LogRecord_t;

// ========== 管理员RFID卡结构（带有效期） ==========
typedef struct {
    byte uid[4];
    char name[MAX_NAME_LENGTH];
    bool isActive;
    DateTime_t validFrom;
    DateTime_t validUntil;
    bool isSuperAdmin;
    bool hasUnlockPermission;
} AdminCard_t;

// ========== 库存使用记录 ==========
typedef struct {
    byte supplyType;
    float totalTaken;
    float lastCheckWeight;
    unsigned long lastUpdated;
} UsageRecord_t;

// ========== 异常操作记录 ==========
typedef struct {
    byte adminId[4];
    byte supplyType;
    float weightTaken;
    unsigned long timestamp;
    bool isAnomalous;
} OperationRecord_t;

// ========== 系统状态枚举 ==========
typedef enum {
    STATE_IDLE = 0,
    STATE_AUTHENTICATING,
    STATE_MENU_SELECT,
    STATE_WEIGH_BEFORE,
    STATE_WEIGH_AFTER,
    STATE_LOGGING,
    STATE_SYNCING,
    STATE_ERROR,
    STATE_CONFIG_MENU,
    STATE_CONFIG_SUPPLY,
    STATE_CONFIG_CARD,
    STATE_CONFIG_THRESHOLD,
    STATE_LOW_STOCK_ALERT,
    STATE_LOCKED
} SystemState_t;

// ========== 配置菜单选项 ==========
typedef enum {
    CONFIG_MENU_SUPPLIES = 0,
    CONFIG_MENU_CARDS,
    CONFIG_MENU_THRESHOLDS,
    CONFIG_MENU_EXIT
} ConfigMenuOption_t;

// ========== 动态数据（运行时） ==========
extern SupplyInfo_t g_supplies[];
extern int g_supplyCount;
extern AdminCard_t g_adminCards[];
extern int g_adminCardCount;
extern UsageRecord_t g_usageRecords[];

// ========== 配置文件操作 ==========
#define DEFAULT_SUPPLY_COUNT  10
#define DEFAULT_CARD_COUNT    3

extern const SupplyInfo_t g_defaultSupplies[];
extern const AdminCard_t g_defaultCards[];

#endif // CONFIG_H
