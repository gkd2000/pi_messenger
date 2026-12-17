#include <sys/socket.h>
#include <stdio.h>
#include <string.h>
#include <ifaddrs.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <unistd.h>
#include <assert.h>
#include "../lib/logging.h"
#include "../lib/networking.h"

void print_sockaddr_info(struct sockaddr_in *addr) {
  char ip_str[INET_ADDRSTRLEN];

  // converts the address to a human-readable string and stores the result in ip_str
  if (inet_ntop(AF_INET, &(addr->sin_addr), ip_str, INET_ADDRSTRLEN) == NULL) {
    perror("1inet_ntop` call failed");
    return;
  }
  uint16_t port = ntohs(addr->sin_port);
  printf("IPv4: %s, Port: %u\n", ip_str, port);
}

// This function traverses the network interfaces found by the ifaddrs function call. It is looking for the
// IPv4 `tailscale0' interface.
// If it finds the tailscale interface, it returns the sockaddr struct that contains the IP and family info
int get_interface_ip(int protocol, char *iname, struct sockaddr *addr) {
  struct ifaddrs *ifa, *ifa_it; // "ifa" = interface address. ifa_it is an iterator.

  if (getifaddrs(&ifa) == -1) {
    perror("`getifaddrs` call failed");
    return -1;
  }

  // go through the linked list and look for the network named whatever `iname` is.
  for (ifa_it = ifa; ifa_it != NULL; ifa_it = ifa_it->ifa_next) {
    if (ifa_it->ifa_addr == NULL) { // if this is null, the next if statement fails
      continue;
    }
    if (ifa_it->ifa_addr->sa_family == protocol && strcmp(ifa_it->ifa_name, iname) == 0) {
      break;
    }
  }

  if (ifa_it == NULL) { // did we find it?
    logm(ERROR, "Could not find the interface %s with protocol %d", iname, protocol);
    return -1;
  }

  *addr = *ifa_it->ifa_addr;

  freeifaddrs(ifa);
  return 0;
}

// Build the socket that listens for the connection from the other Raspberry Pi. We find the correct IP via the
// get_tailscale_ip function. That function returns a sockaddr struct, which we cast to a sockaddr_in struct in order
// to bind it to the socket just constructed.
int init_socket(int protocol, char *iname, int port) {
  struct sockaddr this_addr_init = {0};

  int sock_fd = socket(protocol, SOCK_STREAM, 0); // SOCK_STREAM = TCP
  if (sock_fd == -1) {
    perror("`socket` call failed");
    return -1;
  }

  int opt = 1;
  if (setsockopt(sock_fd, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt)) == -1) {
    perror("`setsockopt` call failed"); // it's ok if this fails
  }

  if (get_interface_ip(protocol, iname, &this_addr_init) == -1) { //
    close(sock_fd);
    return -1; // error messages are handled by the function call
  }
  assert(this_addr_init.sa_family == AF_INET && "Somehow the socket address returned by get_tailscale_ip is not `AF_INET`.\n");

  struct sockaddr_in *this_addr = (struct sockaddr_in *)&this_addr_init;
  this_addr->sin_port = htons(port);

  if (bind(sock_fd, (struct sockaddr *) this_addr, sizeof(*this_addr)) == -1) {
    perror("`bind` call failed");
    close(sock_fd);
    return -1;
  }

  return sock_fd;
}
