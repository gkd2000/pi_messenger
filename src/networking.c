#include <sys/socket.h>
#include <stdio.h>
#include <stdlib.h>
#include <stddef.h>
#include <errno.h>
#include <string.h>
#include <ifaddrs.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <unistd.h>
#include <assert.h>
#include <pthread.h>
#include "../lib/logging.h"
#include "../lib/networking.h"

struct __attribute__((packed)) message {
  uint32_t id;
  uint16_t len;
  char data[MAX_MESSAGE_LENGTH];
};

struct __attribute__((packed)) message_ack {
  uint32_t id_fst;
  uint32_t id_lst;
};

const char* iptos(int af) {
  switch (af) {
    case AF_INET: return "IPv4";
    case AF_INET6: return "IPv6";
    default: return "unknown";
  };
}

// This function prints the IP and port information associated with an IPv4 or IPv6 socket
int sockaddr_info(struct sockaddr *addr, char *buff, size_t sz) {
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

      snprintf(buff, sz, "ip: %s, port: %u", ip_str4, port);
      break;
    case AF_INET6:
      struct sockaddr_in6 *addr_temp6 = (struct sockaddr_in6 *)addr;

      char ip_str6[INET6_ADDRSTRLEN];
      if (inet_ntop(addr_temp6->sin6_family, &(addr_temp6->sin6_addr), ip_str6, INET6_ADDRSTRLEN) == NULL) {
        logperrf("1inet_ntop` call failed in `sockaddr_info`");
        return -1;
      }
      port = ntohs(addr_temp6->sin6_port);

      snprintf(buff, sz, "ip: %s, port: %u", ip_str6, port);
      break;
    default:
      logft(ERROR, "address in `sockaddr_info` call is neither ipv4 nor ipv6. writing \"\" instead");
      buff = "";
      port = 0;
      return -1;
  };
  return 0;
}

// This function looks up the interface with whatever name is supplied and graps the associated IPv4 address
// (Hopefully that exists)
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

// Initialize the socket with the designated port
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
    return -1; // error messages are handled by the get_interface_ip function call
  }
  assert(this_addr->sin_family == AF_INET); // We had better have found an IPv4 address

  this_addr->sin_port = htons(port);

  sockaddr_info((struct sockaddr *)this_addr, buff, buff_size);
  logft(INFO, "binding listening socket with info %s", buff);

  if (bind(sock_fd, (struct sockaddr *)this_addr, sizeof(*this_addr)) == -1) {
    logperrf("`bind` call failed");
    close(sock_fd);
    return -1;
  }

  sockaddr_info((struct sockaddr *)this_addr, buff, buff_size);
  logft(INFO, "successfully bound socket");

  return sock_fd;
}

int parse_ack(uint8_t *bs, size_t bs_sz, struct message_ack *out) {
  size_t ack_size = sizeof(struct message_ack);
  if (bs_sz != ack_size) {
    logft(ERROR, "tried to parse an ack bytestring, but it contained %u bytes instead of %u", bs_sz, sizeof(struct message_ack));
    return -1;
  }

  memcpy(out, bs, bs_sz);
  return 0;
}

int parse_message(uint8_t *bs, size_t bs_sz, struct message *out) {
  size_t msg_size = sizeof(struct message);
  if (bs_sz != msg_size) {
    logft(ERROR, "tried to parse a message bytestring, but it contained %u bytes instead of %u", bs_sz, sizeof(struct message));
    return -1;
  }

  memcpy(out, bs, bs_sz);
  return 0;
}

int receive_message(int peer_fd, uint8_t *bs, size_t bs_sz, struct message *msg_out) {
  ssize_t bytes_received = recv(peer_fd, bs, bs_sz, 0);
  if (bytes_received < 0) {
    logperrf("`recv` call failed when receiving a message");
    return -1;
  } else if (bytes_received == 0) {
    logft(WARN, "peer closed the connection without sending a message");
    return 0;
  }

  logft(INFO, "received message bytestring of length %zd bytes", bytes_received);

  if (parse_message(bs, bs_sz, msg_out) == -1) {
    logft(ERROR, "failed to parse the message");
    return -1;
  }

  logft(INFO, "message length: %d, message id: %d, message contents:\n%s", msg_out->len, msg_out->id, msg_out->data);
  return 0;
}

int ack_message(int peer_fd, uint16_t m_id, uint8_t ack) {
  struct message_ack m_ack = {m_id, ack};
  if (send(peer_fd, &m_ack, sizeof(m_ack), 0) == -1) {
    return -1;
  }
  return 0;
}

void *accept_connections (void* arg) {
  logft(INFO, "successfully created the `accept_connections` thread");

  size_t log_buff_sz = 128;
  size_t bs_buff_sz = sizeof(struct message);
  
  char log_buff[log_buff_sz]; // for logging info

  // malloc a bunch of space for receiving info from the other pi
  uint8_t *bs_buff = malloc(bs_buff_sz);
  if (!bs_buff) {
    logperrf("`malloc` failed when allocating space for the bytestring buffer `bs_bff`");
    return NULL;
  }
  struct message *m = malloc(sizeof(struct message));
  if (!m) {
    logperrf("`malloc` failed when allocating space for the message `m`");
    return NULL;
  }
  int *other_pi_fd = malloc(sizeof(int));
  if (!other_pi_fd) {
    logperrf("`malloc` failed when allocating space for `other_pi_fd`");
    return NULL;
  }
  struct sockaddr_in *other_pi_addr = malloc(sizeof(struct sockaddr_in));
  if (!other_pi_addr) {
    logperrf("`malloc` failed when allocating space for `other_pi_addr`");
    return NULL;
  }

  socklen_t addr_len = sizeof(other_pi_addr);

  int *sock_fd = (int *)arg;
  while (1) {
    *other_pi_fd = accept(*sock_fd, (struct sockaddr *)other_pi_addr, &addr_len);
    if (*other_pi_fd == -1) {
      logperrf("`accept` call failed when trying to accept an incoming connection");
    }

    // log the peer's information
    sockaddr_info((struct sockaddr *)other_pi_addr, log_buff, log_buff_sz);
    logft(INFO, "accepted connection");
    logft(INFO, "peer info is %s", log_buff);

    // accept the message
    if (receive_message(*other_pi_fd, bs_buff, bs_buff_sz, m) == -1) {
      logft(ERROR, "failed to accept the message");
      if (ack_message(*other_pi_fd, m->id, MSG_NO_PROCESS) == -1) {
        logft(ERROR, "failed to ack that we could not process the message");
        continue;
      }
      logft(INFO, "successfully ack'd that we could not process the message");
      continue;
    }
    logft(INFO, "successfully parsed the message");

    // send the ack
    if(ack_message(*other_pi_fd, m->id, MSG_OK) == -1) {
      logft(ERROR, "failed to ack that everything is ok");
      continue;
    }
    logft(INFO, "successfully ack'd everything is ok");

    // TODO: do we need to memset the malloc'd variables to 0? probably not... they just get overwritten
  }

  // WARN: this never happens
  free(bs_buff);
  free(m);
  free(other_pi_fd);
  free(other_pi_addr);

  return NULL;
}
