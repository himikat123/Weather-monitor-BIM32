#include <Arduino.h>
#include <WiFi.h>
#include "./narodmon.hpp"

#include "../../config/config.hpp"
#include "../../agregateData/sendData/agregateSendData.hpp"

/**
 * Send data to narodmon
 */
void Narodmon::send() {
    if(String(config.cloud.narodmonSend.lat()) == "" || String(config.cloud.narodmonSend.lon()) == "") {
        Serial.println("No coordinates");
        return;
    }

    String mac = WiFi.macAddress();
    mac.replace(":", "");

    String buf;
    buf.reserve(512); 

    buf = "#BIM" + mac;
    buf += "#" + String(config.cloud.narodmonSend.name());
    buf += "#" + String(config.cloud.narodmonSend.lat());
    buf += "#" + String(config.cloud.narodmonSend.lon());
    
    for(unsigned int i=0; i<12; i++) {
        buf += _fieldsPrepare(i, config.cloud.narodmonSend.metrics(i), mac); 
    }
    buf += "\n##\r\n";

        client.setTimeout(2);
    
    if(!client.connect("narodmon.ru", 8283, 3000)) {
        Serial.println("failed");
        client.stop();
        return;
    }

    client.print(buf);

    unsigned long timeout = millis();
    while(client.available() == 0) {
        if(millis() - timeout > 2000) {
            Serial.println("Client Timeout!");
            client.stop();
            return;
        }
        vTaskDelay(pdMS_TO_TICKS(10));
    }

    while(client.available()) {
        String line = client.readStringUntil('\n');
        line.trim();
        if(line.length() > 0) {
            Serial.println("Successful. Server returned: " + line);
        }
    }
    
    client.stop();
}

/**
 * Prepare data for the desired field according to the settings
 * @param field number
 * @return a string with field name and data
 */
String Narodmon::_fieldsPrepare(unsigned int fieldNum, String metrics, String mac) {
    float data = agregateSendData.sendingData(
        config.cloud.narodmonSend.sensors(fieldNum),
        config.cloud.narodmonSend.types(fieldNum),
        config.cloud.narodmonSend.wsensors(fieldNum),
        config.cloud.narodmonSend.wtypes(fieldNum)
    );

    if(data != -40400.0) {
        String field = "\n#" + metrics + "_" + mac + "#" + String(data);
        return field;
    }

    return "";
}