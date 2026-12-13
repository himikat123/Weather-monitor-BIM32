#include <Arduino.h>
#include "./mqtt.hpp"
#include <PubSubClient.h> // v2.8.0 https://github.com/knolleary/pubsubclient

#include "../../config/config.hpp"
#include "../../agregateData/sendData/agregateSendData.hpp"

/**
 * Initialize MQTT client
 */
void MQTT::init() {
    mqttClient.setServer(config.cloud.mqttSend.broker(), config.cloud.mqttSend.port());
    mqttClient.setSocketTimeout(3);
}

/**
 * MQTT client loop
 */
bool MQTT::loop() {
    static unsigned long lastMqttReconnect = 0;

    if(!mqttClient.connected()) {
        if(millis() - lastMqttReconnect > 15000 || lastMqttReconnect == 0) {
            lastMqttReconnect = millis();
            _reconnect();
        }
    } 
    else mqttClient.loop();

    return mqttClient.connected();
}

/**
 * MQTT client reconnect
 */
void MQTT::_reconnect() {
    Serial.println(SEPARATOR);
    Serial.print("Attempting MQTT connection...");
    if(mqttClient.connect(
        ("BIM32_" + WiFi.macAddress()).c_str(), 
        config.cloud.mqttSend.user(), 
        config.cloud.mqttSend.pass())
    ) Serial.println("connected");
    else {
        Serial.print("failed, rc="); 
        Serial.println(mqttClient.state());
    }
}

/**
 * Send data via MQTT
 */
void MQTT::send() {
    if(!mqttClient.connected()) return;

    bool result = false;
    for(unsigned int i=0; i<12; i++) {
        if(_sendSensorData(i)) {
            result = true;
            mqttClient.loop();
            vTaskDelay(pdMS_TO_TICKS(10)); 
        }
    }
    Serial.println(result ? "sent" : "error");
}

/**
 * Sending data from one sensor
 * @param sensNum sensor number
 */
bool MQTT::_sendSensorData(unsigned int sensNum) {
    float data = agregateSendData.sendingData(
        config.cloud.mqttSend.sensors(sensNum),
        config.cloud.mqttSend.types(sensNum),
        config.cloud.mqttSend.wsensors(sensNum),
        config.cloud.mqttSend.wtypes(sensNum)
    );

    if(data != -40400.0) {
        char cData[12] = "";
        snprintf(cData, 12, "%.2f", data);
        return mqttClient.publish(config.cloud.mqttSend.topics(sensNum), cData);
    }
    return false;
}