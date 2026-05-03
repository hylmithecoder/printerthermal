#include "../include/socketservice.hpp"

namespace PrinterThermal {
    SocketService::SocketService(const std::string& host, int port) {
        sock = socket(AF_INET, SOCK_STREAM, 0);
        serverAddr.sin_family = AF_INET;
        serverAddr.sin_port = htons(port);
        serverAddr.sin_addr.s_addr = inet_addr(host.c_str());
    }

    SocketService::~SocketService() {
        close(sock);
    }

    void SocketService::connectToPrinter() {
        if (connect(sock, (struct sockaddr*)&serverAddr, sizeof(serverAddr)) < 0) {
            throw std::runtime_error("Failed to connect to printer");
        }
    }

    void SocketService::sendData(const std::vector<unsigned char>& data) {
        send(sock, data.data(), data.size(), 0);
    }

    void SocketService::print(const std::string& data) {
        sendData(std::vector<unsigned char>(data.begin(), data.end()));
    }
}