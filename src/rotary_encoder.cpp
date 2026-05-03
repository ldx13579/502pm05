#include "rotary_encoder.h"

RotaryEncoder::RotaryEncoder() {
    lastClkState = HIGH;
    lastDtState = HIGH;
    direction = 0;
    buttonState = HIGH;
    lastButtonState = HIGH;
    lastDebounceTime = 0;
    buttonPressTime = 0;
    longPressDetected = false;
}

RotaryEncoder::~RotaryEncoder() {
}

bool RotaryEncoder::begin() {
    pinMode(ENC_CLK, INPUT_PULLUP);
    pinMode(ENC_DT, INPUT_PULLUP);
    pinMode(ENC_SW, INPUT_PULLUP);
    
    lastClkState = digitalRead(ENC_CLK);
    lastDtState = digitalRead(ENC_DT);
    
    Serial.println(F("Rotary Encoder initialized"));
    return true;
}

void RotaryEncoder::update() {
    unsigned long currentTime = millis();
    direction = 0;
    
    // 读取当前状态
    int currentClk = digitalRead(ENC_CLK);
    int currentDt = digitalRead(ENC_DT);
    int currentSw = digitalRead(ENC_SW);
    
    // 处理旋转编码器
    if (currentClk != lastClkState) {
        // 旋转检测
        if (currentTime - lastDebounceTime > DEBOUNCE_DELAY) {
            if (currentDt != currentClk) {
                // 顺时针旋转
                direction = 1;
            } else {
                // 逆时针旋转
                direction = -1;
            }
            lastDebounceTime = currentTime;
        }
    }
    
    // 处理按钮（低电平有效，因为INPUT_PULLUP）
    if (currentSw != lastButtonState) {
        lastDebounceTime = currentTime;
    }
    
    if ((currentTime - lastDebounceTime) > DEBOUNCE_DELAY) {
        if (currentSw != buttonState) {
            buttonState = currentSw;
            
            if (buttonState == LOW) {
                // 按钮按下
                buttonPressTime = currentTime;
                longPressDetected = false;
            } else {
                // 按钮释放
                if (!longPressDetected) {
                    // 短按事件
                }
            }
        }
        
        // 检测长按
        if (buttonState == LOW && !longPressDetected) {
            if (currentTime - buttonPressTime > 1000) {
                longPressDetected = true;
            }
        }
    }
    
    lastClkState = currentClk;
    lastDtState = currentDt;
    lastButtonState = currentSw;
}

int RotaryEncoder::getDirection() {
    return direction;
}

bool RotaryEncoder::isButtonPressed() {
    // 按钮释放且不是长按
    if (buttonState == HIGH && lastButtonState == LOW && !longPressDetected) {
        return true;
    }
    return false;
}

bool RotaryEncoder::isButtonLongPressed(unsigned long longPressTime) {
    unsigned long currentTime = millis();
    if (buttonState == LOW && (currentTime - buttonPressTime > longPressTime)) {
        longPressDetected = true;
        return true;
    }
    return false;
}

void RotaryEncoder::reset() {
    direction = 0;
    longPressDetected = false;
}
