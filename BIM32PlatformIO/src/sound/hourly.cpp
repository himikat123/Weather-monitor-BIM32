#include <Arduino.h>
#include <TimeLib.h> // v1.6.1 https://playground.arduino.cc/Code/Time/

#include "./sound.hpp"
#include "../globals.hpp"
#include "../config/config.hpp"

bool Sound::_hourlyCheck() {
    uint16_t fromM = config.sound.hourFrom(false) * 60 + config.sound.hourFrom(true);
    uint16_t toM = config.sound.hourTo(false) * 60 + config.sound.hourTo(true);
    uint16_t nowM = hour() * 60 + minute();

    if(fromM < toM) return (fromM <= nowM && nowM < toM);
    else return (nowM >= fromM || nowM < toM);
}

/** 
 * Check if it is time to play hourly signal and playing
 */
void Sound::hourlySignal() {
    const uint32_t current = now();
    const uint32_t hourStart = current - current % 3600;
    if(current - hourStart >= HOURLY_START_WINDOW_SECONDS || _hourly_rang == hourStart) return;

    if(_isAllowed()) {
        _hourly_rang = hourStart;
        play(1, hour(current), hourStart);
    }
}