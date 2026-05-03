#include "config.h"

SupplyInfo_t g_supplies[MAX_SUPPLIES_COUNT];
int g_supplyCount = 0;

AdminCard_t g_adminCards[MAX_ADMIN_COUNT];
int g_adminCardCount = 0;

UsageRecord_t g_usageRecords[MAX_SUPPLIES_COUNT];

const SupplyInfo_t g_defaultSupplies[] = {
    {0, "Centrifuge Tube", 1.5f, 50.0f, 500.0f, 100.0f, true, 100.0f, 3.0f},
    {1, "Reagent Bottle", 50.0f, 200.0f, 1000.0f, 300.0f, true, 500.0f, 3.0f},
    {2, "Gloves", 5.0f, 100.0f, 200.0f, 50.0f, true, 100.0f, 3.0f},
    {3, "Pipette Tips", 0.5f, 20.0f, 100.0f, 30.0f, true, 50.0f, 3.0f},
    {4, "Petri Dish", 10.0f, 100.0f, 300.0f, 80.0f, true, 150.0f, 3.0f},
    {5, "Filter Paper", 2.0f, 50.0f, 100.0f, 20.0f, true, 50.0f, 3.0f},
    {6, "Alcohol Wipes", 3.0f, 80.0f, 200.0f, 50.0f, true, 80.0f, 3.0f},
    {7, "Syringe", 8.0f, 60.0f, 100.0f, 30.0f, true, 60.0f, 3.0f},
    {8, "Needle", 0.3f, 10.0f, 50.0f, 10.0f, true, 20.0f, 3.0f},
    {9, "Other", 0.0f, 0.0f, 0.0f, 0.0f, true, 0.0f, 3.0f}
};

const AdminCard_t g_defaultCards[] = {
    {{0xDE, 0xAD, 0xBE, 0xEF}, "Admin_1", true, 
     {2024, 1, 1, 0, 0, 0}, {2030, 12, 31, 23, 59, 59}, true, true},
    {{0x12, 0x34, 0x56, 0x78}, "Admin_2", true,
     {2024, 1, 1, 0, 0, 0}, {2026, 12, 31, 23, 59, 59}, false, true},
    {{0xAA, 0xBB, 0xCC, 0xDD}, "Admin_3", true,
     {2024, 1, 1, 0, 0, 0}, {2025, 12, 31, 23, 59, 59}, false, false}
};
