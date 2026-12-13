#include <Arduino.h>
#include <HTTPClient.h>
#include "./thingspeak.hpp"

#include "../../config/config.hpp"

/**
 * Send data to thingspeak
 */
void Thingspeak::send() {
    if(String(config.cloud.thingspeakSend.wrkey()) == "") {
        Serial.println("No Write API Key");
        return;
    }

    String url;
    url.reserve(256);
    url = "http://api.thingspeak.com/update?api_key=" + String(config.cloud.thingspeakSend.wrkey());
    for(unsigned int i=0; i<8; i++) {
        url += _fieldPrepare(i);
    }

    HTTPClient client;
    client.setConnectTimeout(4000);
    client.setTimeout(4000);

    if(client.begin(url)) {
        int httpCode = client.GET();
        if(httpCode == HTTP_CODE_OK) Serial.println("successful");
        else Serial.println("error, code: " + String(httpCode));
        client.end();
    }
}