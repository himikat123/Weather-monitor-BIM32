#include <Arduino.h> 

#include "./taskData.hpp"
#include "../globals.hpp"
#include "../config/config.hpp"
#include "../state/state.hpp"
#include "../network/network.hpp"

/**
 * Time synchronization with NTP server
 */
void TaskData::_timeSyncNTP() {
    static unsigned long ntpInterval = 0;

    if(config.clock.ntpPeriod() > 0) {
        if((millis() - _ntp_update) > ntpInterval || _ntp_update == 0) {
            _ntp_update = millis();
            Serial.println(SEPARATOR);
            Serial.println("NTP synchronization... ");
            
            if(state.net_connected) {
                timeNTP.syncNTP();
                if(state.clockSynchronized) ntpInterval = config.clock.ntpPeriod() * 60000UL;
                else ntpInterval = 10000UL;
            } 
            else {
                state.clockSynchronized = false;
                Serial.println("No internet connection, retry in 10s");
                ntpInterval = 10000UL;
            }

            vTaskDelay(pdMS_TO_TICKS(100));
        }
    }
}