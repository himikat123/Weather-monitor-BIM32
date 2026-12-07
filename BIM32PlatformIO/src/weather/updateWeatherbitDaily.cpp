#include <Arduino.h>
#include <TimeLib.h>

#include "./weather.hpp"
#include "../config/config.hpp"
#include "../state/state.hpp"
#include "../globals.hpp"

/**
 * Update daily forecast from weatherbit.io
 */
void Weather::_updateWeatherbitDaily(void) {
    String appid = String(config.weather.appid(WEATHERBIT));
    if(appid == "") {
        Serial.println("Weatherbit.io: No APPID");
        return;
    }

    Serial.println(SEPARATOR);
    Serial.println("Weatherbit.io: daily forecast update... ");
  
    String url;
    url.reserve(200);
    url = "http://api.weatherbit.io/v2.0/forecast/daily?days=5";
    if(config.weather.citysearch() == 0) url += "&city=" + String(config.weather.city());
    else if(config.weather.citysearch() == 1) url += "&city_id=" + String(config.weather.cityid());
    else if(config.weather.citysearch() == 2) url += "&lat=" + String(config.weather.lat()) + "&lon=" + String(config.weather.lon());
    url += "&key=" + appid;

    if(state.debugWether) Serial.println(url);

    HTTPClient clientDaily;
    clientDaily.setConnectTimeout(5000);
    clientDaily.setTimeout(5000);

    if(clientDaily.begin(url)) {
        int httpCode = clientDaily.GET();
        if(httpCode == HTTP_CODE_OK) {
            JsonDocument filter;
            filter["data"][0]["high_temp"] = true;
            filter["data"][0]["min_temp"] = true;
            filter["data"][0]["wind_spd"] = true;
            filter["data"][0]["weather"]["code"] = true;

            JsonDocument forecast;
            DeserializationError errorForecast;

            if(state.debugWether) {
                String httpData = clientDaily.getString();
                Serial.println(httpData);
                errorForecast = deserializeJson(forecast, httpData, DeserializationOption::Filter(filter));
            } 
            else errorForecast = deserializeJson(forecast, clientDaily.getStream(), DeserializationOption::Filter(filter));

            if(errorForecast) {
                Serial.println("Weatherbit.io: daily forecast deserialization error");
                clientDaily.end();
                return;
            }

            unsigned int maxDays = (DAYS > 5) ? 5 : DAYS;
            for(unsigned int i=0; i<maxDays; i++) {
                state.weather.daily.tMax[i] = forecast["data"][i]["high_temp"] | 40400.0;
                state.weather.daily.tMin[i] = forecast["data"][i]["min_temp"] | 40400.0;
                state.weather.daily.wind[i] = forecast["data"][i]["wind_spd"] | -1.0;
                state.weather.daily.icon[i] = _weatherbitIcon(forecast["data"][i]["weather"]["code"].as<int>() | 0);
            }

            state.weather.daily.time = now();
            Serial.print("Weatherbit.io: daily forecast updated successfully at: ");
            Serial.printf("%02d:%02d:%02d\r\n", hour(), minute(), second());
        } 
        else Serial.printf("Weatherbit.io: daily forecast update error, code: %d\r\n", httpCode);
        clientDaily.end();
    }
}