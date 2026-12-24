#include <common.h>

char Displayed_Msg[MAX_MESSAGE_LENGTH];
pthread_mutex_t Msg_Lock = PTHREAD_MUTEX_INITIALIZER;
pthread_cond_t New_Msg_To_Show = PTHREAD_COND_INITIALIZER;

static size_t get_message_size(message_t *m) {
  return (sizeof(*m) + m->len * sizeof(m->data[0]));
}

// This function prints the IP and port information associated with an IPv4 or IPv6 socket
int Sockaddr_Info(struct sockaddr *addr, char *buff, size_t sz, bool port_data) {
  uint16_t port;
  struct sockaddr_in *addr_temp4;
  struct sockaddr_in6 *addr_temp6;
  switch (addr->sa_family) {
    case AF_INET:
      addr_temp4 = (struct sockaddr_in *)addr;

      char ip_str4[INET_ADDRSTRLEN];
      if (inet_ntop(addr_temp4->sin_family, &(addr_temp4->sin_addr), ip_str4, INET_ADDRSTRLEN) == NULL) {
        logperrf("1inet_ntop` call failed in `Sockaddr_Info`");
        return -1;
      }
      port = ntohs(addr_temp4->sin_port);

      if (port_data == true) {
        snprintf(buff, sz, "ip: %s, port: %u", ip_str4, port);
      } else {
        snprintf(buff, sz, "ip: %s", ip_str4);
      }
      break;
    case AF_INET6: // the same exact code but with a 6 everywhere. sigh...
      addr_temp6 = (struct sockaddr_in6 *)addr;

      char ip_str6[INET6_ADDRSTRLEN];
      if (inet_ntop(addr_temp6->sin6_family, &(addr_temp6->sin6_addr), ip_str6, INET6_ADDRSTRLEN) == NULL) {
        logperrf("1inet_ntop` call failed in `Sockaddr_Info`");
        return -1;
      }
      port = ntohs(addr_temp6->sin6_port);

      if (port_data == true) {
        snprintf(buff, sz, "ip: %s, port: %u", ip_str6, port);
      } else {
        snprintf(buff, sz, "ip: %s", ip_str6);
      }
      break;
    default:
      logft(ERROR, "address in `Sockaddr_Info` call is neither ipv4 nor ipv6. writing \"\" instead");
      buff = "";
      port = 0;
      return -1;
  };
  return 0;
}

static int dns_resolve(char *name, struct sockaddr_storage *out, int fam) {
  struct addrinfo hints, *res;

  size_t log_buff_sz = 128;
  char log_buff[log_buff_sz]; // for logging info

  memset(&hints, 0, sizeof(hints));
  hints.ai_family = fam;

  int err_cd;
  if ((err_cd = getaddrinfo(name, NULL, &hints, &res)) != 0) {
    logft(ERROR, "`getaddrinfo` call failed: %s", gai_strerror(err_cd));
    return -1;
  }

  if (!res) {
    logft(ERROR, "failed to find any addresses matching hostname: %s", name);
    return -1;
  }

  Sockaddr_Info(res->ai_addr, log_buff, log_buff_sz, false);
  logft(INFO, "dns lookup found info %s for the hostname `%s`", log_buff, name);

  memset(out, 0, sizeof(*out));

  if (res->ai_family == AF_INET) {
    struct sockaddr_in *ipv4 = (struct sockaddr_in *)res->ai_addr;
    memcpy(out, (struct sockaddr *)ipv4, sizeof(*ipv4));
    freeaddrinfo(res);
    return 0;
  } else if (res->ai_family == AF_INET6) {
    struct sockaddr_in6 *ipv6 = (struct sockaddr_in6 *)res->ai_addr;
    memcpy(out, (struct sockaddr *)ipv6, sizeof(*ipv6));
    freeaddrinfo(res);
    return 0;
  } else {
    logft(ERROR, "`dns_resolve` got an address with an unsupported family type (neither ipv4 nor ipv6)");
    freeaddrinfo(res);
    return -1;
  }
}

int Deliver_Message(char *hostname, int port, message_t *m) {
  int sock_fd = socket(AF_INET, SOCK_STREAM, 0); // open a IPv4 TCP connection
  if (sock_fd == -1) {
    logperrf("`socket` call failed when trying to send a message");
    return -1;
  }

  struct sockaddr_storage addr = {0};
  if (dns_resolve(hostname, &addr, AF_INET) != 0) {
    logft(ERROR, "`dns_resolve` failed when trying to send a message");
    return -1;
  }
  assert(addr.ss_family == AF_INET);

  struct sockaddr_in *to_addr = (struct sockaddr_in *)&addr;

  to_addr->sin_port = htons(port);

  if (connect(sock_fd, (struct sockaddr *)to_addr, sizeof(*to_addr)) < 0) {
    logperrf("`connect` call failed when trying to send a message");
    close(sock_fd);
    return -1;
  }

  const size_t m_sz = get_message_size(m);
  ssize_t bytes_sent = send(sock_fd, m, m_sz, 0);
  if (bytes_sent == -1){
    logperrf("`send` call failed when trying to send a message");
    return -1;
  } else if (*((size_t *)&bytes_sent) < m_sz) { // the casting...
    logft(WARN, "`send` call reports that not all of the message was sent");
    // so long as our messages have a max length of MAX_MESSAGE_LENGTH, enforced by our buffers, this case should never
    // happen. TCP guarantees all bytes are transmitted or none are.
    // return ??;
  }

  logft(INFO, "successfully sent the entire message");

  return 0;
}

void Update_Displayed_Msg(char *new_msg, int new_msg_len) {
  // Lock before updating Displayed_Msg
  pthread_mutex_lock(&Msg_Lock);

  // Update message
  memcpy (Displayed_Msg, new_msg, new_msg_len);
  Displayed_Msg[new_msg_len] = '\0';

  pthread_cond_signal(&New_Msg_To_Show);

  pthread_mutex_unlock(&Msg_Lock);
}
