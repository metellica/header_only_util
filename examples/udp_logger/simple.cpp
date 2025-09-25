#include <header_only_util/UdpLogger.hpp>

int main() {
  UDP_LOG_INIT("127.0.0.1", 40001);
  UDP_LOG_INF("Hello, world!");
  return 0;
}