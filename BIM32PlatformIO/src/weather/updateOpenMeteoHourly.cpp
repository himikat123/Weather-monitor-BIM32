#include <Arduino.h>
#include <HTTPClient.h>
#include <JSON_Decoder.h> // https://github.com/Bodmer/JSON_Decoder
#include <TimeLib.h>

#include "./weather.hpp"
#include "../config/config.hpp"
#include "../state/state.hpp"
#include "../globals.hpp"

/**
 * Update hourly forecast from open-meteo.com
 */
void Weather::_updateOpenMeteoHourly() {
    Serial.println(SEPARATOR);
    Serial.println("Open-meteo.com: hourly forecast update... ");
  
    String url;
    url.reserve(280);
    url = "http://api.open-meteo.com/v1/forecast";
    url += "?latitude=" + String(config.weather.lat());
    url += "&longitude=" + String(config.weather.lon());
    url += "&hourly=temperature_2m,precipitation_probability,weather_code,surface_pressure,wind_speed_10m,wind_direction_10m";
    url += "&wind_speed_unit=ms&timeformat=unixtime&timezone=auto&forecast_days=6";

    if(state.debugWether) Serial.println(url);

    HTTPClient clientHourly;
    clientHourly.setConnectTimeout(5000);
    clientHourly.setTimeout(5000);

    if(clientHourly.begin(url)) {
        int httpCode = clientHourly.GET();
        if(httpCode == HTTP_CODE_OK) {
            JsonDocument filter;
            filter["utc_offset_seconds"] = true;
            filter["hourly"]["time"] = true;
            filter["hourly"]["temperature_2m"] = true;
            filter["hourly"]["precipitation_probability"] = true;
            filter["hourly"]["weather_code"] = true;
            filter["hourly"]["surface_pressure"] = true;
            filter["hourly"]["wind_speed_10m"] = true;
            filter["hourly"]["wind_direction_10m"] = true;

            JsonDocument forecast;
            DeserializationError errorForecast;

            if(state.debugWether) {
                String httpData = clientHourly.getString();
                Serial.println(httpData);
                errorForecast = deserializeJson(forecast, httpData, DeserializationOption::Filter(filter));
            } 
            else errorForecast = deserializeJson(forecast, clientHourly.getStream(), DeserializationOption::Filter(filter));

            if(errorForecast) {
                Serial.println("Open-meteo.com: hourly forecast deserialization error");
                clientHourly.end();
                return;
            }

            time_t utc = forecast["utc_offset_seconds"] | 0;
            uint8_t n = 0;

            for(uint8_t i=0; i<144; i++) {
                time_t t = forecast["hourly"]["time"][i] | 0;
                if(t == 0) break;

                uint8_t hr = hour(t + utc);
                if(hr % 3 == 0 && (t + utc) >= now()) {
                    state.weather.hourly.date[n]      = t + utc;
                    state.weather.hourly.temp[n]      = forecast["hourly"]["temperature_2m"][i] | 40400.0;
                    state.weather.hourly.prec[n]      = forecast["hourly"]["precipitation_probability"][i] | 0.0;
                    state.weather.hourly.icon[n]      = _openMeteoIcon(forecast["hourly"]["weather_code"][i] | 0);
                    state.weather.hourly.pres[n]      = forecast["hourly"]["surface_pressure"][i] | 40400.0;
                    state.weather.hourly.windSpeed[n] = forecast["hourly"]["wind_speed_10m"][i] | -1.0;
                    state.weather.hourly.windDir[n]   = forecast["hourly"]["wind_direction_10m"][i] | 0.0;

                    if(n<39) n++;
                    else break;
                }
            }

            state.weather.hourly.time = now();
            Serial.print("Open-meteo.com: hourly forecast updated successfully at: ");
            Serial.printf("%02d:%02d:%02d\r\n", hour(), minute(), second());
        } 
        else Serial.printf("Open-meteo.com: hourly forecast update error, code: %d\r\n", httpCode);

        clientHourly.end();
    }
}