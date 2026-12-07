#include <Arduino.h>
#include <TimeLib.h> 

#include "./taskData.hpp"
#include "../config/config.hpp"
#include "../state/state.hpp"
#include "../network/network.hpp"
#include "../weather/weather.hpp"
#include "../sensors/sensors.hpp"

void TaskData::_updateWeather() { 
    static unsigned long lastWeatherAttempt = 0;
    static unsigned long weatherRetryInterval = 0;
    uint32_t weatherUpd = (config.weather.provider() == 1) ? 3600 : 1200;

    if(state.debugWether || ((now() - weather.get_currentUpdated() > weatherUpd) && (millis() - lastWeatherAttempt > weatherRetryInterval))) {
        lastWeatherAttempt = millis();
        Serial.println(SEPARATOR);
        Serial.println("Current weather update... ");
        
        if(state.net_connected) {
            weather.update();
            sensors.get_ds3231_timeDate();
            if(now() - weather.get_currentUpdated() > weatherUpd) weatherRetryInterval = 10000UL;
            else weatherRetryInterval = 0;
        } 
        else {
            Serial.println("No internet connection, retry in 10s");
            weatherRetryInterval = 10000UL;
        }
        state.debugWether = false;
    }
}