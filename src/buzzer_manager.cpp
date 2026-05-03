#include "buzzer_manager.h"
#include "config.h"

BuzzerManager::BuzzerManager() {
    alarmActive = false;
    alarmNextBeepTime = 0;
    alarmFrequency = 2000;
}

BuzzerManager::~BuzzerManager() {
}

bool BuzzerManager::begin() {
    pinMode(BUZZER_PIN, OUTPUT);
    digitalWrite(BUZZER_PIN, LOW);
    Serial.println(F("Buzzer initialized"));
    return true;
}

void BuzzerManager::beep(int frequency, int durationMs) {
    tone(BUZZER_PIN, frequency, durationMs);
}

void BuzzerManager::playSound(BuzzerSoundType_t soundType) {
    switch (soundType) {
        case BUZZER_SOUND_SUCCESS:
            playSuccess();
            break;
        case BUZZER_SOUND_ERROR:
            playError();
            break;
        case BUZZER_SOUND_WARNING:
            playWarning();
            break;
        case BUZZER_SOUND_LOCKED:
            playLocked();
            break;
        case BUZZER_SOUND_CLICK:
            playClick();
            break;
        default:
            break;
    }
}

void BuzzerManager::playSuccess() {
    beep(2000, 100);
    delay(100);
    beep(2500, 100);
    delay(100);
    beep(3000, 150);
}

void BuzzerManager::playError() {
    for (int i = 0; i < 3; i++) {
        beep(1000, 200);
        delay(200);
    }
}

void BuzzerManager::playWarning() {
    for (int i = 0; i < 2; i++) {
        beep(1500, 150);
        delay(150);
        beep(1200, 150);
        delay(150);
    }
}

void BuzzerManager::playLocked() {
    for (int i = 0; i < 5; i++) {
        beep(800, 300);
        delay(200);
    }
}

void BuzzerManager::playClick() {
    beep(1000, 50);
}

void BuzzerManager::setAlarmActive(bool active) {
    alarmActive = active;
    if (active) {
        alarmNextBeepTime = millis();
        Serial.println(F("Buzzer alarm activated"));
    } else {
        stopAll();
        Serial.println(F("Buzzer alarm deactivated"));
    }
}

bool BuzzerManager::isAlarmActive() {
    return alarmActive;
}

void BuzzerManager::update() {
    if (!alarmActive) {
        return;
    }
    
    unsigned long currentTime = millis();
    if (currentTime >= alarmNextBeepTime) {
        beep(1000, 100);
        alarmNextBeepTime = currentTime + 1000;
    }
}

void BuzzerManager::stopAll() {
    noTone(BUZZER_PIN);
    digitalWrite(BUZZER_PIN, LOW);
    alarmActive = false;
}
