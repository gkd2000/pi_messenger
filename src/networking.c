#include <sys/socket.h>
#include <stdio.h>
#include <errno.h>
#include <string.h>
#include <ifaddrs.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <unistd.h>
#include <assert.h>
#include "../lib/logging.h"
#include "../lib/networking.h"

const char* iptos(int af) {
  switch (af) {
    case AF_INET: return "IPv4";
    case AF_INET6: return "IPv6";
    default: return "unknown";
  };
}

int sockaddr_info(struct sockaddr *addr, char *buff, size_t buffer_size) {
  uint16_t port;

  switch (addr->sa_family) {
    case AF_INET:
      struct sockaddr_in *addr_temp4 = (struct sockaddr_in *)addr;

      char ip_str4[INET_ADDRSTRLEN];
      if (inet_ntop(addr_temp4->sin_family, &(addr_temp4->sin_addr), ip_str4, INET_ADDRSTRLEN) == NULL) {
        logperrf("1inet_ntop` call failed in `sockaddr_info`");
        return -1;
      }
      port = ntohs(addr_temp4->sin_port);

      snprintf(buff, buffer_size, "ip: %s, port: %u", ip_str4, port);
      break;
    case AF_INET6:
      struct sockaddr_in6 *addr_temp6 = (struct sockaddr_in6 *)addr;

      char ip_str6[INET6_ADDRSTRLEN];
      if (inet_ntop(addr_temp6->sin6_family, &(addr_temp6->sin6_addr), ip_str6, INET6_ADDRSTRLEN) == NULL) {
        logperrf("1inet_ntop` call failed in `sockaddr_info`");
        return -1;
      }
      port = ntohs(addr_temp6->sin6_port);
      
      snprintf(buff, buffer_size, "ip: %s, port: %u", ip_str6, port);
      break;
    default:
      logft(ERROR, "address in `sockaddr_info` call is neither ipv4 nor ipv6. writing \"\" instead");
      buff = "";
      port = 0;
      return -1;
  };
  return 0;
}

int get_interface_ip(char *iname, struct sockaddr *addr) {
  struct ifaddrs *ifa, *ifa_it; // "ifa" = interface address. ifa_it is an iterator.

  if (getifaddrs(&ifa) == -1) {
    logperrf("`getifaddrs` call failed");
    return -1;
  }

  // go through the linked list and look for the network named whatever `iname` is.
  for (ifa_it = ifa; ifa_it != NULL; ifa_it = ifa_it->ifa_next) {
    if (ifa_it->ifa_addr == NULL) { // if this is null, the next if statement fails
      continue;
    }
    if (ifa_it->ifa_addr->sa_family == AF_INET && strcmp(ifa_it->ifa_name, iname) == 0) {
      break;
    }
  }

  if (ifa_it == NULL) { // did we find it?
    logft(ERROR, "could not find the interface %s with protocol IPv4", iname);
    return -1;
  }

  logft(INFO, "found interface %s with protocol IPv4", iname);

  *addr = *ifa_it->ifa_addr;

  freeifaddrs(ifa);
  return 0;
}

int init_socket(char *iname, int port) {
  struct sockaddr_storage this_addr_s = {0};
  struct sockaddr_in *this_addr = (struct sockaddr_in *)&this_addr_s;

  size_t buff_size = 256;
  char buff[buff_size]; // for printing socket info

  int sock_fd = socket(AF_INET, SOCK_STREAM, 0); // SOCK_STREAM = TCP
  if (sock_fd == -1) {
    logperrf("`socket` call failed");
    return -1;
  }

  int opt = 1;
  if (setsockopt(sock_fd, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt)) == -1) {
    logperrf("`setsockopt` call failed"); // it's ok if this fails
  }

  if (get_interface_ip(iname, (struct sockaddr *)this_addr) == -1) { //
    close(sock_fd);
    return -1; // error messages are handled by the function call
  }
  assert(this_addr->sin_family == AF_INET);

  this_addr->sin_port = htons(port);

  sockaddr_info((struct sockaddr *)this_addr, buff, buff_size);
  logft(INFO, "binding socket with info %s", buff);

  if (bind(sock_fd, (struct sockaddr *)this_addr, sizeof(*this_addr)) == -1) {
    logperrf("`bind` call failed");
    close(sock_fd);
    return -1;
  }

  sockaddr_info((struct sockaddr *)this_addr, buff, buff_size);
  logft(INFO, "successfully bound socket");

  return sock_fd;
}
