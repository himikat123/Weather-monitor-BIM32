#include <Arduino.h>
#include <ArduinoJson.h> // v7.0.3 https://arduinojson.org/?utm_source=meta&utm_medium=library.properties
#include <HTTPClient.h>
#include "./thingspeak.hpp"

#include <TimeLib.h> // v1.6.1 https://playground.arduino.cc/Code/Time/
#include "../../timeNTP/timeNTP.hpp"
#include "../../config/config.hpp"
#include "../../state/state.hpp"

/**
 * Receive data from weather history repository
 */
void Thingspeak::receiveHistory() {
    if(String(config.cloud.history.channelID()) == "" || 
       String(config.cloud.history.rdkey()) == "") {
        Serial.println("No Channel ID or Read API Key");
        return;
    }

    String url;
    url.reserve(200);
    url = "http://api.thingspeak.com/channels/" + String(config.cloud.history.channelID());
    url += "/feeds.json?api_key=" + String(config.cloud.history.rdkey()) + "&results=24";

    HTTPClient client;
    client.setConnectTimeout(5000);
    client.setTimeout(5000);

    if(client.begin(url)) {
        int httpCode = client.GET();
        if(httpCode == HTTP_CODE_OK) {
            JsonDocument filter;
            filter["feeds"][0]["created_at"] = true;
            for(int f=1; f<=7; f++) {
                filter["feeds"][0]["field" + String(f)] = true;
            }

            JsonDocument root;
            DeserializationError error = deserializeJson(root, client.getStream(), DeserializationOption::Filter(filter));
            if(error) {
                Serial.println("Deserialization error");
                client.end();
                return;
            }

            JsonArray feeds = root["feeds"].as<JsonArray>();
            for(int i=0; i<24; i++) {
                if(i >= feeds.size()) {
                    for(int s=0; s<7; s++) state.thing.historyData[s][i] = -99.0;
                    state.thing.historyTime[i] = 0;
                    continue;
                }

                state.thing.historyData[0][i] = feeds[i]["field1"].isNull() ? -99.0 : feeds[i]["field1"];
                state.thing.historyData[1][i] = feeds[i]["field2"].isNull() ? -99.0 : feeds[i]["field2"];
                state.thing.historyData[2][i] = feeds[i]["field3"].isNull() ? -99.0 : feeds[i]["field3"];
                state.thing.historyData[3][i] = feeds[i]["field4"].isNull() ? -99.0 : feeds[i]["field4"];
                state.thing.historyData[4][i] = feeds[i]["field5"].isNull() ? -99.0 : feeds[i]["field5"];
                state.thing.historyData[5][i] = feeds[i]["field6"].isNull() ? -99.0 : feeds[i]["field6"];
                state.thing.historyData[6][i] = feeds[i]["field7"].isNull() ? -99.0 : feeds[i]["field7"];

                const char* thing_tm = feeds[i]["created_at"];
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

                    state.thing.historyTime[i] = makeTime(tmth);
                    state.thing.historyTime[i] += config.clock.utc() * 3600;
                    state.thing.historyTime[i] += (config.clock.dlst() && timeNTP.isSummertime()) ? 3600 : 0;
                }
            }
            state.thing.updated = true;
            Serial.println("successful");
        } 
        else Serial.println("error, code: " + String(httpCode));
        client.end();
    }
}