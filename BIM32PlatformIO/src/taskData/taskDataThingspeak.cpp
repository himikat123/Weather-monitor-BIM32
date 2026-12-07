#include <Arduino.h> 

#include "./taskData.hpp"
#include "../globals.hpp"
#include "../state/state.hpp"
#include "../config/config.hpp"
#include "../network/network.hpp"
#include "../cloud/thingspeak/thingspeak.hpp"

/**
 * Receive data from thingspeak
 */
void TaskData::_receiveThingspeak() {
    static unsigned long receiveInterval = 0;

    if(config.cloud.thingspeakReceive.period() > 0) {
        if((millis() - _thingspeakReceive) > receiveInterval || _thingspeakReceive == 0) {
            _thingspeakReceive = millis();
            Serial.println(SEPARATOR);
            Serial.println("Receive data from thingspeak.com... ");
            
            if(state.net_connected) {
                thingspeak.receive();
                receiveInterval = config.cloud.thingspeakReceive.period() * 60000UL;
            } 
            else {
                Serial.println("No internet connection, retry in 10s");
                receiveInterval = 10000UL;
            }
        }
    }
}

/**
 * Send data to thingspeak
 */
void TaskData::_sendThingspeak() {
    static unsigned long sendInterval = 0;

    if(config.cloud.thingspeakSend.period() > 0) {
        if((millis() - _thingspeakSend) > sendInterval || _thingspeakSend == 0) {
            _thingspeakSend = millis();
            Serial.println(SEPARATOR);
            Serial.println("Send data to thingspeak.com... ");
            
            if(state.net_connected) {
                thingspeak.send();
                sendInterval = config.cloud.thingspeakSend.period() * 60000UL;
            } 
            else {
                Serial.println("No internet connection, retry in 10s");
                sendInterval = 10000UL;
            }
        }
    }
}