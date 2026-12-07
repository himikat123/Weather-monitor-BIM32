#include <Arduino.h>
#include <TimeLib.h> 

#include "./taskData.hpp"
#include "../config/config.hpp"
#include "../cloud/thingspeak/thingspeak.hpp"
#include "../network/network.hpp"
#include "../state/state.hpp"

void TaskData::_updateHistoryRepository() {
    static time_t historyInterval = 0;

    if(config.cloud.history.period() > 0) {
        if((now() - _historyUpdate) > historyInterval || _historyUpdate == 0) {
            _historyUpdate = now();

            if(state.net_connected) {
                Serial.println(SEPARATOR);
                Serial.println("Send data to weather history repository... ");
                thingspeak.sendHistory();

                Serial.println(SEPARATOR);
                Serial.println("Receive data from weather history repository... ");
                thingspeak.receiveHistory();

                historyInterval = config.cloud.history.period() * 60;
            } 
            else {
                Serial.println(SEPARATOR);
                Serial.println("History repository: No internet connection, retry in 10s");
                historyInterval = 10; // now() считает в секундах, поэтому ставим 10
            }
        }
    }
}