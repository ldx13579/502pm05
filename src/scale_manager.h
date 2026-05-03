#ifndef SCALE_MANAGER_H
#define SCALE_MANAGER_H

#include <Arduino.h>
#include "config.h"

// 轻量级HX711驱动（避免库依赖问题）
class HX711 {
public:
    HX711(byte dout, byte pd_sck, byte gain = 128);
    ~HX711();
    
    bool begin();
    bool isReady();
    long read();
    long readAverage(byte times = 10);
    void setGain(byte gain = 128);
    void powerDown();
    void powerUp();
    
    void setOffset(long offset);
    long getOffset();
    void setScale(float scale);
    float getScale();
    
    float getUnits(byte times = 1);
    void tare(byte times = 10);
    
private:
    byte PD_SCK;
    byte DOUT;
    byte GAIN;
    long OFFSET;
    float SCALE;
    
    unsigned long shiftInSlow();
};

class ScaleManager {
public:
    ScaleManager();
    ~ScaleManager();
    
    bool begin();
    
    // 校准功能
    void tare();  // 去皮
    void calibrate(float knownWeight, byte readings = 10);
    
    // 读取重量
    float getWeight(byte readings = 5);
    float getStableWeight(int stableTimeMs = 1000, float tolerance = 0.5f);
    
    // 计算差值
    float calculateDifference(float weightBefore, float weightAfter);
    
    // 配置
    void setCalibrationFactor(float factor);
    float getCalibrationFactor();
    
    // 调试
    long getRawReading();
    
private:
    HX711* hx711;
    float calibrationFactor;
};

#endif // SCALE_MANAGER_H
