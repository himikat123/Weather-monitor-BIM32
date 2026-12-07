#include <Arduino.h>
#include <TimeLib.h>
#include <OpenWeather.h> // v0.3.0 https://github.com/Bodmer/OpenWeather/tree/main?tab=readme-ov-file

#include "./weather.hpp"
#include "../config/config.hpp"
#include "../state/state.hpp"
#include "../globals.hpp"

/**
 * Update 3 hourly forecast from openweathermap.org
 */
void Weather::_updateOpenweathermapHourly(void) {
    if(_lat == 0.0 && _lon == 0.0) {
        Serial.println("Hourly forecast skipped: no coordinates");
        return;
    }

    if(ESP.getFreeHeap() < 35000) {
        Serial.printf("Hourly forecast skipped: low heap (%u bytes)\r\n", ESP.getFreeHeap());
        return;
    }

    Serial.println(SEPARATOR);
    Serial.println("Hourly forecast update... ");

    OW_Weather ow;
    OW_forecast *forecast = new OW_forecast;
    if(forecast == nullptr) {
        Serial.println("Memory allocation failed for OW_forecast");
        return;
    }

    bool parsed = ow.getForecast(
        forecast, 
        String(config.weather.appid(OPENWEATHERMAP)), 
        String(_lat, 4), 
        String(_lon, 4), 
        "metric", "en", false
    );

    if(parsed) {
        state.weather.hourly.time = now();

        unsigned int maxSlots = (DAYS * 8 > 40) ? 40 : (DAYS * 8);

        for(unsigned int n=0; n<maxSlots; n++) {
            state.weather.hourly.date[n]      = forecast->dt[n];
            state.weather.hourly.icon[n]      = forecast->icon[n].toInt();
            state.weather.hourly.temp[n]      = forecast->temp[n];
            state.weather.hourly.pres[n]      = forecast->pressure[n];
            state.weather.hourly.windSpeed[n] = round(forecast->wind_speed[n]);
            state.weather.hourly.windDir[n]   = forecast->wind_deg[n];
            state.weather.hourly.prec[n]      = forecast->prec[n];
        }

        Serial.print("Hourly forecast updated successfully at: ");
        Serial.printf("%02d:%02d:%02d\r\n", hour(), minute(), second());

        _calculateDaily();
    } 
    else Serial.println("Hourly forecast update error");

    delete forecast;
}