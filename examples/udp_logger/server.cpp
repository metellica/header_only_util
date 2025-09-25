#pragma once
#ifdef _WIN32
#define _WINSOCK_DEPRECATED_NO_WARNINGS
#include <ws2tcpip.h>
#pragma comment(lib, "Ws2_32.lib")
#define CLOSESOCKET closesocket
#define SOCKLEN_T int
#else
#include <arpa/inet.h>
#include <sys/socket.h>
#include <unistd.h>
#define CLOSESOCKET close
#define INVALID_SOCKET -1
#define SOCKET int
#define SOCKLEN_T size_t
#endif

#include <atomic>
#include <chrono>
#include <cstdarg>
#include <cstring>
#include <ctime>
#include <iomanip>
#include <iostream>
#include <mutex>
#include <sstream>
#include <string>
#include <vector>

#ifdef _WIN32
class WSA_Initializer {
public:
  WSA_Initializer() {
    WSADATA wsaData;
    WSAStartup(MAKEWORD(2, 2), &wsaData);
  }
  ~WSA_Initializer() { WSACleanup(); }
};

static WSA_Initializer wsa_initializer;
#endif

int main(int argc, char *argv[]) {
  int port = 40001;
  if (argc == 2) {
    port = atoi(argv[1]);
  } else if (argc > 2) {
    std::cerr << "Usage: " << argv[0] << " [port]" << std::endl;
    return 1;
  }
  SOCKET sock = socket(AF_INET, SOCK_DGRAM, 0);
  if (sock == INVALID_SOCKET) {
    std::cerr << "Failed to create socket" << std::endl;
    return 1;
  }
  sockaddr_in addr;
  addr.sin_family = AF_INET;
  addr.sin_port = htons(port);
  addr.sin_addr.s_addr = INADDR_ANY;
  if (bind(sock, (sockaddr *)&addr, sizeof(addr)) == SOCKET_ERROR) {
    std::cerr << "Failed to bind socket" << std::endl;
    return 1;
  }
  std::cout << "Server is running on port " << port << std::endl;
  char buffer[1024 * 16];
  while (true) {
    sockaddr_in client_addr;
    int client_addr_len = sizeof(client_addr);
    int bytes_received = recvfrom(sock, buffer, sizeof(buffer), 0,
                                  (sockaddr *)&client_addr, &client_addr_len);
    if (bytes_received == SOCKET_ERROR) {
      std::cerr << "Failed to receive data" << std::endl;
      continue;
    }
    // std::cout << "Received data from " << inet_ntoa(client_addr.sin_addr) <<
    // ":"
    //           << ntohs(client_addr.sin_port) << std::endl;
    std::cout << std::string(buffer, bytes_received) << std::endl;
  }
  return 0;
}