#include <Arduino.h> 

#include "./taskData.hpp"
#include "../globals.hpp"
#include "../state/state.hpp"
#include "../config/config.hpp"
#include "../network/network.hpp"

void TaskData::_sendNarodmon() {
    static unsigned long retryInterval = 0; 

    if(config.cloud.narodmonSend.period() > 0) {
        if((millis() - _narodmonSend) > retryInterval || _narodmonSend == 0) {
            _narodmonSend = millis();
            Serial.println(SEPARATOR);
            Serial.println("Send data to narodmon.ru... ");

            if(state.net_connected) {
                narodmon.send();
                retryInterval = config.cloud.narodmonSend.period() * 60000UL;
            } 
            else {
                Serial.println("No internet connection, retry in 10s");
                retryInterval = 10000UL; 
            }
        }
    }
}