#include <sys/socket.h>
#include <stdio.h>
#include <string.h>
#include <ifaddrs.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <unistd.h>
#include <assert.h>
#include "../lib/networking.h"

void print_sockaddr_info(struct sockaddr_in *addr) {
  char ip_str[INET_ADDRSTRLEN];

  // converts the address to a human-readable string and stores the result in ip_str
  if (inet_ntop(AF_INET, &(addr->sin_addr), ip_str, INET_ADDRSTRLEN) == NULL) {
    perror("inet_ntop failed to convert the address to a string.\n");
    return;
  }
  uint16_t port = ntohs(addr->sin_port);
  printf("IPv4: %s, Port: %u\n", ip_str, port);
}

// This function traverses the network interfaces found by the ifaddrs function call. It is looking for the
// IPv4 `tailscale0' interface.
// If it finds the tailscale interface, it returns the sockaddr struct that contains the IP and family info
int get_tailscale_ip(struct sockaddr *addr) {
  struct ifaddrs *ifa, *ifa_it; // "ifa" = interface address. ifa_it is an iterator.

  if (getifaddrs(&ifa) == -1) {
    perror("Failed to get network interfaces: `ifaddrs` call failed.\n");
    return -1;
  }

  // go through the linked list and look for the `tailscale0` network
  for (ifa_it = ifa; ifa_it != NULL; ifa_it = ifa_it->ifa_next) {
    if (ifa_it->ifa_addr == NULL) {
      continue;
    }
    if (ifa_it->ifa_addr->sa_family == AF_INET && strcmp(ifa_it->ifa_name, "tailscale0") == 0) {
      break;
    }
  }

  if (ifa_it == NULL) { // did we find it?
    perror("Could not find the `tailscale0` interface. Is tailscale running?\n");
    return -1;
  }

  *addr = *ifa_it->ifa_addr;

  freeifaddrs(ifa);
  return 0;
}

// Build the socket that listens for the connection from the other Raspberry Pi. We find the correct IP via the
// get_tailscale_ip function. That function returns a sockaddr struct, which we cast to a sockaddr_in struct in order
// to bind it to the socket just constructed.
int init_socket() {
  struct sockaddr this_addr_init = {0};

  int sock_fd = socket(AF_INET, SOCK_STREAM, 0); // AF_INET = IPv4, SOCK_STREAM = TCP
  if (sock_fd == -1) {
    perror("Failed to initialize the socket.\n");
    return -1;
  }

  int opt = 1;
  if (setsockopt(sock_fd, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt)) == -1) {
    perror("Failed to set the `SO_REUSEADDR` socket option.\n"); // it's ok if this fails
  }

  if (get_tailscale_ip(&this_addr_init) == -1) { //
    close(sock_fd);
    return -1; // error messages are handled by the function call
  }
  assert(this_addr_init.sa_family == AF_INET && "Somehow the socket address returned by get_tailscale_ip is not `AF_INET`.\n");

  struct sockaddr_in *this_addr = (struct sockaddr_in *)&this_addr_init;
  this_addr->sin_port = htons(SOCKET_PORT);

  if (bind(sock_fd, (struct sockaddr*) this_addr, sizeof(*this_addr)) == -1) {
    perror("Failed to bind the socket.\n");
    close(sock_fd);
    return -1;
  }

  return sock_fd;
}

// TODO: remove the #define for the port, remove the hardcoded "tailscale0", these should be flags
