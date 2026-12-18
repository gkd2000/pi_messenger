#include <sys/socket.h>
#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>
#include <stddef.h>
#include <errno.h>
#include <string.h>
#include <ifaddrs.h>
#include <netinet/in.h>
#include <netdb.h>
#include <arpa/inet.h>
#include <unistd.h>
#include <assert.h>
#include <pthread.h>
#include "../lib/logging.h"
#include "../lib/networking.h"

extern char* this_pi_hostname;
extern char* other_pi_hostname;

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

// Initialize the listening socket with the designated port
int init_listening_socket(char *iname, int port) {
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
  if (setsockopt(sock_fd, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt)) != 0) {
    logperrf("`setsockopt` call failed"); // it's ok if this fails
  }

  if (get_interface_ip(iname, (struct sockaddr *)this_addr) != 0) { //
    close(sock_fd);
    return -1; // error messages are handled by the get_interface_ip function call
  }
  assert(this_addr->sin_family == AF_INET); // We had better have found an IPv4 address

  this_addr->sin_port = htons(port);

  sockaddr_info((struct sockaddr *)this_addr, buff, buff_size);
  logft(INFO, "binding listening socket with info %s", buff);

  if (bind(sock_fd, (struct sockaddr *)this_addr, sizeof(*this_addr)) != 0) {
    logperrf("`bind` call failed");
    close(sock_fd);
    return -1;
  }

  sockaddr_info((struct sockaddr *)this_addr, buff, buff_size);
  logft(INFO, "successfully bound socket");

  return sock_fd;
}

int parse_ack(uint8_t *bs, size_t bs_sz, message_ack_t *out) {
  size_t ack_size = sizeof(message_ack_t);
  if (bs_sz != ack_size) {
    logft(ERROR, "tried to parse an ack bytestring, but it contained %u bytes instead of %u", bs_sz, sizeof(message_ack_t));
    return -1;
  }

  memcpy(out, bs, bs_sz);
  return 0;
}

int parse_message(uint8_t *bs, size_t bs_sz, message_t *out) {
  size_t msg_size = sizeof(message_t);
  if (bs_sz != msg_size) {
    logft(ERROR, "tried to parse a message bytestring, but it contained %u bytes instead of %u", bs_sz, sizeof(message_t));
    return -1;
  }

  memcpy(out, bs, bs_sz);
  return 0;
}

int receive_message(int peer_fd, uint8_t *bs, size_t bs_sz, message_t *msg_out) {
  ssize_t bytes_received = recv(peer_fd, bs, bs_sz, 0);
  if (bytes_received < 0) {
    logperrf("`recv` call failed when receiving a message");
    return -1;
  } else if (bytes_received == 0) {
    logft(WARN, "peer closed the connection without sending a message");
    // TODO: memcpy some stuff like an invalid ID so that we know no message has been received
    return 0;
  }

  logft(INFO, "received message bytestring of length %zd bytes", bytes_received);

  if (parse_message(bs, bs_sz, msg_out) != 0) {
    logft(ERROR, "failed to parse the message");
    return -1;
  }

  logft(INFO, "message length: %d, message id: %d, message contents on next line:", msg_out->len, msg_out->id);
  logft(INFO, "%s", msg_out->data);
  return 0;
}

int ack_message(int peer_fd, uint16_t m_id, uint8_t ack) {
  message_ack_t m_ack = {m_id, ack};
  if (send(peer_fd, &m_ack, sizeof(m_ack), 0) == -1) {
    logperrf("`send` call failed when acking a message");
    return -1;
  }
  return 0;
}

void *accept_connections (void* arg) {
  logft(INFO, "successfully created the `accept_connections` thread");
  int *sock_fd = (int *)arg;

  size_t log_buff_sz = 128;
  size_t bs_buff_sz = sizeof(message_t);
  
  char log_buff[log_buff_sz]; // for logging info

  uint8_t bs_buff[bs_buff_sz]; // bytestring buffer holds exactly 1 message
  message_t m;

  int other_pi_fd;
  struct sockaddr_in other_pi_addr;
  socklen_t addr_len = sizeof(other_pi_addr);

  while (1) { //HACK: this thread just runs forever and is never gracefully shutdown
    other_pi_fd = accept(*sock_fd, (struct sockaddr *)&other_pi_addr, &addr_len);
    if (other_pi_fd == -1) {
      logperrf("`accept` call failed when trying to accept an incoming connection");
    }

    // log the peer's information
    sockaddr_info((struct sockaddr *)&other_pi_addr, log_buff, log_buff_sz);
    logft(INFO, "accepted connection");
    logft(INFO, "peer info is %s", log_buff);

    // accept the message
    if (receive_message(other_pi_fd, bs_buff, bs_buff_sz, &m) != 0) {
      logft(ERROR, "failed to accept the message");
      if (ack_message(other_pi_fd, m.id, MSG_NO_PROCESS) != 0) {
        logft(ERROR, "failed to ack that we could not process the message");
        continue;
      }
      logft(INFO, "successfully ack'd that we could not process the message");
      continue;
    }
    logft(INFO, "successfully parsed the message");

    // send the ack
    if(ack_message(other_pi_fd, m.id, MSG_OK) == -1) {
      logft(ERROR, "failed to ack that everything is ok"); // TODO: try to ack a few more times?
      continue;
    }
    logft(INFO, "successfully ack'd everything is ok");

    //TODO: process the received message
  }

  logft(INFO, "`accept_connections_thread` cleaning up and quitting..."); //WARN: this never happens
  return NULL;
}

int dns_resolve(char *name, struct sockaddr_storage *out) { // will find IPv4 or IPv6, it doesn't care
  struct addrinfo hints, *res;

  size_t log_buff_sz = 128;
  char log_buff[log_buff_sz]; // for logging info

  memset(&hints, 0, sizeof(hints));
  hints.ai_family = AF_UNSPEC;

  if (getaddrinfo(name, NULL, &hints, &res) != 0) {
    logperrf("`getaddrinfo` call failed");
    return -1;
  }

  if (!res) {
    logft(ERROR, "failed to find any addresses matching hostname: %s", name);
    return -1;
  }

  sockaddr_info(res->ai_addr, log_buff, log_buff_sz);
  logft(INFO, "dns lookup found info %s for the hostname `%s`", log_buff, name);

  memset(out, 0, sizeof(*out));

  if (res->ai_family == AF_INET) {
    struct sockaddr_in *ipv4 = (struct sockaddr_in *)res->ai_addr;
    memcpy(out, (struct sockaddr *)ipv4, sizeof(*ipv4));
    free(res);
    return 0;
  } else { //must be ipv6
    struct sockaddr_in6 *ipv6 = (struct sockaddr_in6 *)res->ai_addr;
    memcpy(out, (struct sockaddr *)ipv6, sizeof(*ipv6));
    free(res);
    return 0;
  }
}

int send_message(char *hostname, int port, message_t *msg) {
  int sock_fd = socket(AF_INET, SOCK_STREAM, 0); // open a IPv4 TCP connection
  if (sock_fd == -1) {
    logperrf("`socket` call failed when trying to send a message");
    return -1;
  }

  struct sockaddr_storage addr = {0};
  if (dns_resolve(hostname, &addr) != 0) {
    logft(ERROR, "`dns_resolve` failed when trying to send a message");
    return -1;
  }
  assert(addr.ss_family == AF_INET || addr.ss_family == AF_INET6); // DNS lookup has to return one of these
  
  struct sockaddr to_addr = {0};

  if (addr.ss_family == AF_INET) {
    ((struct sockaddr_in *)&addr)->sin_port = htons(port);
    to_addr = *((struct sockaddr *) (struct sockaddr_in *)&addr);
  } else {
    ((struct sockaddr_in6 *)&addr)->sin6_port = htons(port);
    to_addr = *((struct sockaddr *) (struct sockaddr_in6 *)&addr);
  }

  if (connect(sock_fd, &to_addr, sizeof(to_addr)) < 0) {
    logperrf("`connect` call failed when trying to send a message");
    close(sock_fd);
    return -1;
  }

  ssize_t bytes_sent = send(sock_fd, msg, sizeof(*msg), 0);
  if (bytes_sent == -1){
    logperrf("`send` call failed when trying to send a message");
    return -1;
  } else if (*((size_t *)&bytes_sent) < sizeof(*msg)) {
    logft(WARN, "`send` call reports that not all of the message was sent");
  }

  logft(INFO, "successfully sent the entire message");

  // TODO: await ack to ensure everything went OK

  return 0;
}
