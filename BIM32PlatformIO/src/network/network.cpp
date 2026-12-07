#include <Arduino.h>
#include <WiFi.h>
#include <ESP32Ping.h> // v1.6 https://github.com/marian-craciunescu/ESP32Ping

#include "./network.hpp"
#include "../config/config.hpp"
#include "../state/state.hpp"

/**
 * Checking for internet access
 */
bool Network::isConnected() {
    return WiFi.status() == WL_CONNECTED;
}

/**
 * Connect to WiFi network
 */
void Network::connect() {
    Serial.println(SEPARATOR);
    Serial.println("Connecting to WiFi...");
    Serial.println("Known networks:");

    bool anySSID = false;
    for(unsigned int i=0; i<NETWORKS; i++) {
        if(String(config.network.ssid(i)) != "") {
            Serial.printf("\tNet %d: %s\r\n", i, config.network.ssid(i));
            anySSID = true;
        }
    }

    if(anySSID) {
        WiFi.persistent(false);
        WiFi.setSleep(false);
        if(!state.apMode) {
            WiFi.mode(WIFI_STA);
            WiFi.disconnect();
        }

        if(WiFi.status() != WL_CONNECTED) {
            int numberOfNetworks = WiFi.scanNetworks();
            int knownNetwork = -1;
            for(int i=0; i<numberOfNetworks; i++) {
                for(int k=0; k<NETWORKS; k++) {
                    if(WiFi.SSID(i) == config.network.ssid(k)) {
                        knownNetwork = k;
                        break;
                    }
                }
                if(knownNetwork >= 0) break;
            }
            WiFi.scanDelete();

            if(knownNetwork >= 0) {
                Serial.print("Connecting to "); Serial.println(config.network.ssid(knownNetwork));
                _connecting(knownNetwork);
            } 
            else {
                Serial.println("No known networks found, trying network 1 (hidden)");
                _connecting(0); 
            }
        }
    } 
    else {
        Serial.println("No WiFi networks configured");
        runAccessPoint();
    }
}

void Network::_connecting(uint8_t num) {
    if(config.network.type()) {
        Serial.println("Configure static IP address");
        IPAddress ip, subnet, gateway, dns1, dns2;
        if(
            ip.fromString(String(config.network.ip())) && 
            gateway.fromString(String(config.network.gw())) && 
            subnet.fromString(String(config.network.mask())) &&
            dns1.fromString(String(config.network.dns1())) && 
            dns2.fromString(String(config.network.dns2()))
        ) {
            WiFi.config(ip, gateway, subnet, dns1, dns2);
        } 
        else {
            Serial.println("Error, switching back to dynamic IP");
            WiFi.config(INADDR_NONE, INADDR_NONE, INADDR_NONE);
        }
    } 
    else WiFi.config(INADDR_NONE, INADDR_NONE, INADDR_NONE);

    WiFi.setHostname("BIM32");
    WiFi.begin(config.network.ssid(num), config.network.pass(num));

    unsigned int attempts = 0;
    while(WiFi.status() != WL_CONNECTED) {
        vTaskDelay(pdMS_TO_TICKS(500));
        Serial.print(".");
        if(++attempts > 30) break;
    }

    if(WiFi.status() == WL_CONNECTED) {
        Serial.println(" connected");
        Serial.print("IP address: "); Serial.println(WiFi.localIP().toString());
        WiFi.setAutoReconnect(true);
    } 
    else Serial.println(" failed");
}

/**
 * Start Access point
 */
void Network::runAccessPoint() {
    if(!state.apMode) {
        state.apMode = true;
        Serial.println();
        Serial.println(SEPARATOR);
        Serial.println("Start Access Point mode");
        Serial.print("Network: "); Serial.println(config.accessPoint.ssid());
        Serial.print("Password: "); Serial.println(config.accessPoint.pass());
        Serial.println("IP address: 192.168.4.1");

        WiFi.persistent(false);
        WiFi.setSleep(false);
        WiFi.setAutoReconnect(false);

        WiFi.mode(WIFI_MODE_APSTA);
        WiFi.softAP(config.accessPoint.ssid(), config.accessPoint.pass());
        
        Serial.println(SEPARATOR);
        Serial.println();
    }
}


/**
 * Scan available networks
 */
void Network::startAsyncScan() {
    if(WiFi.scanComplete() != WIFI_SCAN_RUNNING) {
        WiFi.scanNetworks(true);
    }
}

void Network::checkAsyncScan() {
    int n = WiFi.scanComplete();
    if(n >= 0) {
        state.network.nets = (n > 30) ? 30 : n;
        for(unsigned int i = 0; i < state.network.nets; i++) {
            WiFi.SSID(i).toCharArray(state.network.ssids[i], sizeof(state.network.ssids[i]));
            state.network.rssis[i] = abs(WiFi.RSSI(i));
        }
        WiFi.scanDelete();
    }
}

void Network::requestScan() {
    _scanRequested = true;
}

void Network::handleScan() {
    if(_scanRequested) {
        _scanRequested = false;
        startAsyncScan();
    }
    checkAsyncScan();
}