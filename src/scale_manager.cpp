#include "scale_manager.h"

// ========== HX711 底层驱动实现 ==========
HX711::HX711(byte dout, byte pd_sck, byte gain) {
    PD_SCK = pd_sck;
    DOUT = dout;
    OFFSET = 0;
    SCALE = 1.0f;
    setGain(gain);
}

HX711::~HX711() {
}

bool HX711::begin() {
    pinMode(PD_SCK, OUTPUT);
    pinMode(DOUT, INPUT);
    digitalWrite(PD_SCK, LOW);
    
    if (!isReady()) {
        powerUp();
        delay(100);
    }
    
    Serial.println(F("HX711 Scale initialized"));
    return true;
}

bool HX711::isReady() {
    return digitalRead(DOUT) == LOW;
}

void HX711::setGain(byte gain) {
    switch (gain) {
        case 128:
            GAIN = 1;
            break;
        case 64:
            GAIN = 3;
            break;
        case 32:
            GAIN = 2;
            break;
    }
    digitalWrite(PD_SCK, LOW);
    read();
}

unsigned long HX711::shiftInSlow() {
    unsigned long value = 0;
    
    for (byte i = 0; i < 24; ++i) {
        digitalWrite(PD_SCK, HIGH);
        delayMicroseconds(1);
        value = value << 1;
        digitalWrite(PD_SCK, LOW);
        delayMicroseconds(1);
        
        if (digitalRead(DOUT)) {
            value++;
        }
    }
    
    value = value ^ 0x800000;
    
    for (int i = 0; i < GAIN; i++) {
        digitalWrite(PD_SCK, HIGH);
        delayMicroseconds(1);
        digitalWrite(PD_SCK, LOW);
        delayMicroseconds(1);
    }
    
    return value;
}

long HX711::read() {
    while (!isReady()) {
        delay(1);
    }
    return (long)shiftInSlow();
}

long HX711::readAverage(byte times) {
    long sum = 0;
    for (byte i = 0; i < times; i++) {
        sum += read();
    }
    return sum / times;
}

void HX711::powerDown() {
    digitalWrite(PD_SCK, LOW);
    digitalWrite(PD_SCK, HIGH);
    delayMicroseconds(70);
}

void HX711::powerUp() {
    digitalWrite(PD_SCK, LOW);
    delay(100);
}

void HX711::setOffset(long offset) {
    OFFSET = offset;
}

long HX711::getOffset() {
    return OFFSET;
}

void HX711::setScale(float scale) {
    SCALE = scale;
}

float HX711::getScale() {
    return SCALE;
}

float HX711::getUnits(byte times) {
    return (readAverage(times) - OFFSET) / SCALE;
}

void HX711::tare(byte times) {
    long sum = readAverage(times);
    setOffset(sum);
}

// ========== ScaleManager 高层实现 ==========
ScaleManager::ScaleManager() {
    hx711 = new HX711(HX711_DOUT, HX711_SCK, 128);
    calibrationFactor = HX711_CALIBRATION_FACTOR;
}

ScaleManager::~ScaleManager() {
    delete hx711;
}

bool ScaleManager::begin() {
    hx711->begin();
    hx711->setScale(calibrationFactor);
    tare();
    return true;
}

void ScaleManager::tare() {
    hx711->tare(10);
    Serial.println(F("Scale tared (zeroed)"));
}

void ScaleManager::calibrate(float knownWeight, byte readings) {
    if (knownWeight <= 0) return;
    
    long rawValue = hx711->readAverage(readings) - hx711->getOffset();
    calibrationFactor = (float)rawValue / knownWeight;
    hx711->setScale(calibrationFactor);
    
    Serial.print(F("Calibration factor: "));
    Serial.println(calibrationFactor);
}

float ScaleManager::getWeight(byte readings) {
    float weight = hx711->getUnits(readings);
    
    if (weight < 0.1f && weight > -0.1f) {
        weight = 0.0f;
    }
    
    return weight;
}

float ScaleManager::getStableWeight(int stableTimeMs, float tolerance) {
    unsigned long startTime = millis();
    float lastWeight = getWeight(3);
    float currentWeight;
    
    while (millis() - startTime < (unsigned long)stableTimeMs) {
        currentWeight = getWeight(3);
        
        if (abs(currentWeight - lastWeight) > tolerance) {
            startTime = millis();
            lastWeight = currentWeight;
        }
        
        delay(50);
    }
    
    return lastWeight;
}

float ScaleManager::calculateDifference(float weightBefore, float weightAfter) {
    float difference = weightBefore - weightAfter;
    
    if (difference < 0) {
        difference = 0;
    }
    
    return difference;
}

void ScaleManager::setCalibrationFactor(float factor) {
    calibrationFactor = factor;
    hx711->setScale(factor);
}

float ScaleManager::getCalibrationFactor() {
    return calibrationFactor;
}

long ScaleManager::getRawReading() {
    return hx711->read();
}
