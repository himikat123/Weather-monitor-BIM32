#pragma once
#include <Arduino.h>

class Network {
    private:
        Network() {}

        volatile bool _scanRequested = false;

        void _connecting(uint8_t num);

    public:
        static Network& getInstance() {
            static Network instance;
            return instance;
        }

        Network(const Network&) = delete;
        void operator=(const Network&) = delete;

        bool isConnected();
        void connect();
        void runAccessPoint();
        void startAsyncScan();
        void checkAsyncScan();
        void requestScan();
        void handleScan();
};

inline Network& network = Network::getInstance();