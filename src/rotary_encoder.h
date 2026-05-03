#ifndef ROTARY_ENCODER_H
#define ROTARY_ENCODER_H

#include <Arduino.h>
#include "config.h"

class RotaryEncoder {
public:
    RotaryEncoder();
    ~RotaryEncoder();
    
    bool begin();
    
    // 轮询更新状态（在loop中调用）
    void update();
    
    // 获取旋转方向：-1（左转）, 0（无变化）, 1（右转）
    int getDirection();
    
    // 检查按钮是否被按下（消抖处理）
    bool isButtonPressed();
    
    // 检查按钮是否被长按（长按时间毫秒）
    bool isButtonLongPressed(unsigned long longPressTime = 1000);
    
    // 重置状态
    void reset();
    
private:
    int lastClkState;
    int lastDtState;
    int direction;
    bool buttonState;
    bool lastButtonState;
    unsigned long lastDebounceTime;
    unsigned long buttonPressTime;
    bool longPressDetected;
    
    static const unsigned long DEBOUNCE_DELAY = 50;
};

#endif // ROTARY_ENCODER_H
