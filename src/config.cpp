#include "config.h"

// ========== 耗材列表定义 ==========
// 注意：unitWeight 和 lowThreshold 需要根据实际情况校准
const SupplyInfo_t g_supplies[] = {
    {SUPPLY_CENTRIFUGE_TUBE,   "Centrifuge Tube", 1.5f,   50.0f},   // 离心管
    {SUPPLY_REAGENT_BOTTLE,    "Reagent Bottle",  50.0f,  200.0f},  // 试剂瓶
    {SUPPLY_GLOVES,             "Gloves",          5.0f,   100.0f},   // 手套
    {SUPPLY_PIPETTE_TIPS,       "Pipette Tips",    0.5f,   20.0f},    // 吸头
    {SUPPLY_PETRI_DISH,         "Petri Dish",      10.0f,  100.0f},   // 培养皿
    {SUPPLY_FILTER_PAPER,       "Filter Paper",    2.0f,   50.0f},    // 滤纸
    {SUPPLY_ALCOHOL_WIPES,      "Alcohol Wipes",   3.0f,   80.0f},    // 酒精棉片
    {SUPPLY_SYRINGE,            "Syringe",         8.0f,   60.0f},    // 注射器
    {SUPPLY_NEEDLE,             "Needle",          0.3f,   10.0f},     // 针头
    {SUPPLY_OTHER,              "Other",           0.0f,   0.0f}       // 其他
};

const int g_supplyCount = sizeof(g_supplies) / sizeof(g_supplies[0]);

// ========== 管理员RFID卡列表定义 ==========
// 替换为实际的RFID卡UID (4字节)
const AdminCard_t g_adminCards[] = {
    // 示例卡片，请根据实际卡片修改UID
    {{0xDE, 0xAD, 0xBE, 0xEF}, "Admin_1"},
    {{0x12, 0x34, 0x56, 0x78}, "Admin_2"},
    {{0xAA, 0xBB, 0xCC, 0xDD}, "Admin_3"}
};

const int g_adminCardCount = sizeof(g_adminCards) / sizeof(g_adminCards[0]);
