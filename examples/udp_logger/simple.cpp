#include <header_only_util/UdpLogger.hpp>

int main(int argc, char *argv[]) {
  if (argc != 2) {
    std::cerr << "Usage: " << argv[0] << " <host>:<port>" << std::endl;
    return 1;
  }
  std::string host_port = argv[1];
  size_t colon_pos = host_port.find(':');
  if (colon_pos == std::string::npos) {
    std::cerr << "Usage: " << argv[0] << " <host>:<port>" << std::endl;
    return 1;
  }
  std::string host = host_port.substr(0, colon_pos);
  int port = atoi(host_port.substr(colon_pos + 1).c_str());
  UDP_LOG_INIT(host, port);
  UDP_LOG_INF("Hello, world!");
  return 0;
}