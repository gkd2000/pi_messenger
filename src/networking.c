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

int parse_ack(uint8_t *bytes, size_t sz, struct message_ack *out) {
  size_t ack_size = sizeof(struct message_ack);
  if (sz != ack_size) {
    logft(ERROR, "tried to parse an ack bytestring, but it contained %u bytes instead of %u", sz, sizeof(struct message_ack));
    return -1;
  }

  memcpy(out, bytes, sz);
  return 0;
}

struct message* parse_messages(uint8_t *bytes, size_t bytes_sz, uint32_t *out_len) {
  uint32_t num_messages; // surely 2 billion is large enough
  memcpy(&num_messages, bytes, sizeof(num_messages));

  if (num_messages <= 0) {
    logft(WARN, "sender claims they are sending a nonpositive number of messages. ignoring.");
    *out_len = 0;
    return NULL;
  }

  uint32_t bytestring_max_messages = (bytes_sz - sizeof(num_messages)) / sizeof(struct message);
  uint32_t go_until = (bytestring_max_messages < num_messages) ? bytestring_max_messages : num_messages;

  struct message *msgs = malloc(num_messages * sizeof(struct message));
  if (!msgs) {
    logperrf("`malloc` call failed");
    logft(ERROR, "failed to allocate space for the messages being recieved, aborting");
    *out_len = 0;
    return NULL;
  }

  fprintf(stderr, "OK\n");
  for (unsigned int i = 0; i < go_until; i++) {
    unsigned int pos = sizeof(num_messages) + i * sizeof(struct message);

    fprintf(stderr, "OK %u\n", i);

    memcpy(&(msgs[i].id), bytes + pos, sizeof(msgs[i].id));
    pos += sizeof(msgs[i].id);
    memcpy(&(msgs[i].len), bytes + pos, sizeof(msgs[i].len));
    pos += sizeof(msgs[i].len);
    memcpy(&(msgs[i].data), bytes + pos, sizeof(msgs[i].data));
  }
  *out_len = num_messages;
  return msgs;
}

void *accept_connections (void* arg) {
  logft(INFO, "successfully created the `accept_connections` thread");

  size_t log_buff_size = 128;
  char log_buff[log_buff_size]; // for logging info

  size_t bytestring_buff_sz = 2 + 1030 * 16; // buffer can receive up to 16 messages at a time
  uint8_t bytestring_buff[bytestring_buff_sz];

  struct message_ack m_ack;

  while (1) {
    int *sock_fd = (int *)arg;
    struct sockaddr_in other_pi_addr;
    socklen_t addr_len = sizeof(other_pi_addr);

    int *other_pi_fd = malloc(sizeof(int));
    if (!other_pi_fd) {
      logperrf("`malloc` failed");
      continue; // restart the loop and try again
    }

    *other_pi_fd = accept(*sock_fd, (struct sockaddr *)&other_pi_addr, &addr_len);
    if (*other_pi_fd == -1) {
      logperrf("`accept` call failed when trying to accept an incoming connection");
      free(other_pi_fd);
    }

    // log the peer's information
    sockaddr_info((struct sockaddr *)&other_pi_addr, log_buff, log_buff_size);
    logft(INFO, "accepted connection");
    logft(INFO, "peer info is %s", log_buff);

    ssize_t bytes_received = recv(*other_pi_fd, bytestring_buff, bytestring_buff_sz, 0);

    if (bytes_received < 0) {
      logperrf("`recv` call failed when receiving a message");
    } else if (bytes_received == 0) {
      logft(INFO, "peer closed the connection");
    }

    logft(INFO, "received message bytestring of length %zd bytes", bytes_received);

    uint32_t num_messages = 0;
    struct message *msgs = parse_messages(bytestring_buff, bytestring_buff_sz, &num_messages);
    if (msgs == NULL) {
      m_ack = (struct message_ack){-1, -1};
      send(*other_pi_fd, &m_ack, sizeof(m_ack), 0);
      continue;
    }

    for(uint32_t i = 0; i < num_messages; i++) {
      logft(INFO, "message length: %d, message id: %d, message contents:\n%s", msgs[i].len, msgs[i].id, msgs[i].data);
    }

    m_ack = (struct message_ack){msgs[0].id, msgs[num_messages-1].id};
    send(*other_pi_fd, &m_ack, sizeof(m_ack), 0);

    free(msgs);
    free(other_pi_fd);
  }

  return NULL; // never happens
}
