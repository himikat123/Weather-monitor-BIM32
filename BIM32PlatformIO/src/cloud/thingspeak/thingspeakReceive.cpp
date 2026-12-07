#include <Arduino.h>
#include <ArduinoJson.h> // v7.0.3 https://arduinojson.org/?utm_source=meta&utm_medium=library.properties
#include <HTTPClient.h>
#include "./thingspeak.hpp"

#include <TimeLib.h> // v1.6.1 https://playground.arduino.cc/Code/Time/
#include "../../timeNTP/timeNTP.hpp"
#include "../../config/config.hpp"
#include "../../state/state.hpp"

/**
 * Receive data from thingspeak
 */
void Thingspeak::receive() {
    if(String(config.cloud.thingspeakReceive.channelID()) == "" || 
       String(config.cloud.thingspeakReceive.rdkey()) == "") {
        Serial.println("No Channel ID or Read API Key");
        return;
    }

    String url;
    url.reserve(200);
    url = "http://api.thingspeak.com/channels/" + String(config.cloud.thingspeakReceive.channelID());
    url += "/feeds.json?api_key=" + String(config.cloud.thingspeakReceive.rdkey()) + "&results=1";

    HTTPClient client;
    client.setConnectTimeout(4000);
    client.setTimeout(4000);

    if(client.begin(url)) {
        client.useHTTP10(true);
        int httpCode = client.GET();
        if(httpCode == HTTP_CODE_OK) {
            JsonDocument root;
            DeserializationError error = deserializeJson(root, client.getStream());
            if(error) {
                Serial.println("Deserialization error");
                client.end();
                return;
            }

            const char* thing_tm = root["feeds"][0]["created_at"];
            state.thing.data[0] = root["feeds"][0]["field1"];
            state.thing.data[1] = root["feeds"][0]["field2"];
            state.thing.data[2] = root["feeds"][0]["field3"];
            state.thing.data[3] = root["feeds"][0]["field4"];    
            state.thing.data[4] = root["feeds"][0]["field5"];
            state.thing.data[5] = root["feeds"][0]["field6"];
            state.thing.data[6] = root["feeds"][0]["field7"];
            state.thing.data[7] = root["feeds"][0]["field8"];

            if(thing_tm != nullptr) {
                TimeElements tmth;
                char buf[22];
                strlcpy(buf, thing_tm, sizeof(buf));
                char* token = strtok(buf, "-");
                if(token) tmth.Year = atoi(token) - 1970;
                token = strtok(NULL, "-");
                if(token) tmth.Month = atoi(token);
                token = strtok(NULL, "T");
                if(token) tmth.Day = atoi(token);
                token = strtok(NULL, ":");
                if(token) tmth.Hour = atoi(token);
                token = strtok(NULL, ":");
                if(token) tmth.Minute = atoi(token);
                token = strtok(NULL, ":");
                if(token) tmth.Second = atoi(token);

                state.thing.time = makeTime(tmth);
                state.thing.time += config.clock.utc() * 3600;
                state.thing.time += (config.clock.dlst() && timeNTP.isSummertime()) ? 3600 : 0;
            }

            Serial.printf("successfully updated at %02d:%02d:%02d\r\n", hour(), minute(), second());
            state.thing.updated = true;
        } 
        else Serial.println("error, code: " + String(httpCode));
        client.end();
    }
}