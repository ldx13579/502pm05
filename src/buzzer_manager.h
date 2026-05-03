#ifndef BUZZER_MANAGER_H
#define BUZZER_MANAGER_H

#include <Arduino.h>

typedef enum {
    BUZZER_SOUND_NONE = 0,
    BUZZER_SOUND_SUCCESS,
    BUZZER_SOUND_ERROR,
    BUZZER_SOUND_WARNING,
    BUZZER_SOUND_LOCKED,
    BUZZER_SOUND_CLICK
} BuzzerSoundType_t;

class BuzzerManager {
public:
    BuzzerManager();
    ~BuzzerManager();
    
    bool begin();
    
    void beep(int frequency, int durationMs);
    void playSound(BuzzerSoundType_t soundType);
    
    void setAlarmActive(bool active);
    bool isAlarmActive();
    
    void update();
    void stopAll();
    
private:
    bool alarmActive;
    unsigned long alarmNextBeepTime;
    int alarmFrequency;
    
    void playSuccess();
    void playError();
    void playWarning();
    void playLocked();
    void playClick();
};

#endif // BUZZER_MANAGER_H
