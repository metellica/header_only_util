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

namespace header_only_util {
class UdpLogger {
public:
  enum Level { DBG, INF, WRN, ERR };

  static bool init(const std::string &host, int port) {
    return instance()._init(host, port);
  }

  static void logf(Level level, const char *fmt, ...) {
    va_list args;
    va_start(args, fmt);
    instance()._logf(level, fmt, args);
    va_end(args);
  }

  // Overloads to allow a single-argument call to behave like log(level, msg)
  static void logf(Level level, const std::string &msg) {
    instance()._log(level, msg);
  }

  static void logfln(Level level, const char *fmt, ...) {
    va_list args;
    va_start(args, fmt);
    instance()._logf(level, fmt, args, true);
    va_end(args);
  }

  static void logfln(Level level, const std::string &msg) {
    instance()._log(level, msg, true);
  }

private:
  SOCKET sock{INVALID_SOCKET};
  sockaddr_in serverAddr{};
  std::mutex mtx;

#ifdef _WIN32
  // Private static function to get a reference to the static counter
  static std::atomic<int> &get_wsa_ref_count() {
    static std::atomic<int> wsa_ref_count(0);
    return wsa_ref_count;
  }

  bool wsa_init() {
    if (get_wsa_ref_count().fetch_add(1) == 0) {
      WSADATA wsaData;
      if (WSAStartup(MAKEWORD(2, 2), &wsaData) != 0) {
        get_wsa_ref_count().fetch_sub(1); // Decrement on failure
        std::cerr << "UDPLogger: WSAStartup failed" << std::endl;
        return false;
      }
    }
    return true;
  }

  void wsa_cleanup() {
    if (get_wsa_ref_count().fetch_sub(1) == 1) {
      WSACleanup();
    }
  }
#endif

  static UdpLogger &instance() {
    static UdpLogger inst;
    return inst;
  }

  bool _init(const std::string &host, int port) {
    std::lock_guard<std::mutex> lock(mtx);

    if (sock != INVALID_SOCKET) {
      CLOSESOCKET(sock);
    }
    sock = socket(AF_INET, SOCK_DGRAM, 0);
    if (sock < 0) {
      std::cerr << "UDPLogger: Failed to create UDP socket" << std::endl;
      return false;
    }

    memset(&serverAddr, 0, sizeof(serverAddr));
    serverAddr.sin_family = AF_INET;
    serverAddr.sin_port = htons(port);

    // Use inet_addr for cross-platform simplicity, accepting its limitations
    // (IPv4 only).
    unsigned long addr = inet_addr(host.c_str());
    if (addr == INADDR_NONE) {
      std::cerr << "UDPLogger: Invalid IP address: " << host << std::endl;
      return false;
    }
    serverAddr.sin_addr.s_addr = addr;
    return true;
  }

  bool _init() {
#if defined(_WIN32)
    char *host = nullptr;
    char *port = nullptr;
    size_t len = 0;
    _dupenv_s(&host, &len, "UDP_LOGGER_HOST");
    _dupenv_s(&port, &len, "UDP_LOGGER_PORT");
    bool result = false;
    if (host && port) {
      result = _init(host, atoi(port));
    }
    if (host)
      free(host);
    if (port)
      free(port);
    return result;
#else
    const char *host = getenv("UDP_LOGGER_HOST");
    const char *port = getenv("UDP_LOGGER_PORT");
    bool result = false;
    if (host && port) {
      result = _init(host, atoi(port));
    }
    return result;
#endif
  }

  void _log(Level level, const std::string &msg, bool ln = false) {
    // std::lock_guard<std::mutex> lock(mtx);

    if (sock == INVALID_SOCKET) {
      std::cerr << "UDPLogger: not initialized!\n";
      return;
    }

    // Timestamp
    auto now = std::chrono::system_clock::now();
    auto tt = std::chrono::system_clock::to_time_t(now);
    auto ms = std::chrono::duration_cast<std::chrono::milliseconds>(
                  now.time_since_epoch()) %
              1000;

    std::ostringstream oss;
    std::tm tm_buf{};
#ifdef _WIN32
    localtime_s(&tm_buf, &tt);
#else
    localtime_r(&tt, &tm_buf);
#endif
    oss << std::put_time(&tm_buf, "%F %T") << "." << std::setfill('0')
        << std::setw(3) << ms.count() << " [" << levelToStr(level) << "] "
        << msg;
    if (ln) {
      oss << '\n';
    }

    std::string out = oss.str();
    sendto(sock, out.c_str(), static_cast<SOCKLEN_T>(out.size()), 0,
           (struct sockaddr *)&serverAddr, sizeof(serverAddr));
  }

  void _logf(Level level, const char *fmt, va_list args, bool ln = false) {
    if (fmt == nullptr) {
      _log(level, "[empty-message]", ln);
      return;
    }

    va_list args_copy;
    va_copy(args_copy, args);

    int required = vsnprintf(nullptr, 0, fmt, args_copy);
    va_end(args_copy);

    if (required < 0) {
      _log(level, "[format-error]", ln);
      return;
    }

    std::vector<char> buffer(static_cast<size_t>(required) + 1);
    vsnprintf(buffer.data(), buffer.size(), fmt, args);
    _log(level, std::string(buffer.data()), ln);
  }

  static const char *levelToStr(Level level) {
    switch (level) {
    case DBG:
      return "DBG"; // 3 chars
    case INF:
      return "INF"; // 3 chars
    case WRN:
      return "WRN"; // 3 chars
    case ERR:
      return "ERR"; // 3 chars
    }
    return "UNKNOWN";
  }

  UdpLogger() {
#ifdef _WIN32
    wsa_init();
#endif
    _init();
  }

  ~UdpLogger() {
    std::lock_guard<std::mutex> lock(mtx);
    if (sock != INVALID_SOCKET) {
      CLOSESOCKET(sock);
      sock = INVALID_SOCKET;
    }
#ifdef _WIN32
    wsa_cleanup();
#endif
  }
};
} // namespace header_only_util

#define UDP_LOG_INIT(host, port) header_only_util::UdpLogger::init(host, port);

#define UDP_LOG_DBG(...)                                                       \
  header_only_util::UdpLogger::logf(header_only_util::UdpLogger::DBG,          \
                                    __VA_ARGS__)
#define UDP_LOG_INF(...)                                                       \
  header_only_util::UdpLogger::logf(header_only_util::UdpLogger::INF,          \
                                    __VA_ARGS__)
#define UDP_LOG_WRN(...)                                                       \
  header_only_util::UdpLogger::logf(header_only_util::UdpLogger::WRN,          \
                                    __VA_ARGS__)
#define UDP_LOG_ERR(...)                                                       \
  header_only_util::UdpLogger::logf(header_only_util::UdpLogger::ERR,          \
                                    __VA_ARGS__)

#define UDP_LOG_DBGLN(...)                                                     \
  header_only_util::UdpLogger::logfln(header_only_util::UdpLogger::DBG,        \
                                      __VA_ARGS__)
#define UDP_LOG_INFLN(...)                                                     \
  header_only_util::UdpLogger::logfln(header_only_util::UdpLogger::INF,        \
                                      __VA_ARGS__)
#define UDP_LOG_WRNLN(...)                                                     \
  header_only_util::UdpLogger::logfln(header_only_util::UdpLogger::WRN,        \
                                      __VA_ARGS__)
#define UDP_LOG_ERRLN(...)                                                     \
  header_only_util::UdpLogger::logfln(header_only_util::UdpLogger::ERR,        \
                                      __VA_ARGS__)
