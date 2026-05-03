#pragma once
#include <iostream>
#include <cstring>
#include <sys/socket.h>
#include <arpa/inet.h>
#include <unistd.h>
#include <vector>

namespace PrinterThermal {
    class SocketService {
    private:
        int sock;
        struct sockaddr_in serverAddr;
    public:
        SocketService(const std::string& host, int port);
        ~SocketService();
        void connectToPrinter();
        void sendData(const std::vector<unsigned char>& data);
        void print(const std::string& data);
    };
}