#include <Arduino.h>

#include "./taskData.hpp"
#include "../globals.hpp"
#include "../state/state.hpp"
#include "../config/config.hpp"
#include "../network/network.hpp"

void TaskData::_sendMqtt() {
    if(config.cloud.mqttSend.period() > 0 && state.net_connected) {
        mqtt.loop();

        if((millis() - _mqttSend) > (config.cloud.mqttSend.period() * 1000UL) || _mqttSend == 0) {
            _mqttSend = millis();
            Serial.println(SEPARATOR);
            Serial.println("Send data via MQTT...");
            mqtt.send(); 
        }
    }
}