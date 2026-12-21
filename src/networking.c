#include <networking.h>

/* Global variables */
extern char* other_pi_ts_name;
extern char* last_message_received;
extern WINDOW *log_win;

/* Local function declarations */
static int receive_message(int peer_fd, uint8_t *bs, size_t bs_sz, message_t *msg_out, const size_t max_msg_sz);

const char* Iptos(int af) {
  switch (af) {
    case AF_INET: return "IPv4";
    case AF_INET6: return "IPv6";
    default: return "unknown";
  };
}

// This function looks up the interface with whatever name is supplied and grabs the first associated IPv4 address
// (Hopefully that exists)
int get_interface_ipv4(char *iname, struct sockaddr *addr) {
  struct ifaddrs *ifa, *ifa_it; // "ifa" = interface address. ifa_it is an iterator.

  if (getifaddrs(&ifa) == -1) {
    logperrf("`getifaddrs` call failed");
    return -1;
  }

  // go through the linked list and look for the network named whatever `iname` is.
  for (ifa_it = ifa; ifa_it != NULL; ifa_it = ifa_it->ifa_next) {
    if (ifa_it->ifa_addr == NULL) { // if this is NULL, the next if statement causes a segfault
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

  logft(ALWAYS, "found interface %s with protocol IPv4", iname);

  *addr = *ifa_it->ifa_addr;

  freeifaddrs(ifa);
  return 0;
}

// Initialize the listening socket with the designated port
int Init_Listening_Socket(char *iname, int port) {
  struct sockaddr_in this_pi_addr = {0};

  size_t buff_size = 128;
  char buff[buff_size]; // for printing socket info

  int sock_fd = socket(AF_INET, SOCK_STREAM, 0); // SOCK_STREAM = TCP
  if (sock_fd == -1) {
    logperrf("`socket` call failed");
    return -1;
  }

  // allow us to reuse the socket address more quickly after the program ends, good for debugging
  int opt = 1;
  if (setsockopt(sock_fd, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt)) != 0) {
    logperrf("`setsockopt` call failed"); // it's ok if this fails
  }

  if (get_interface_ipv4(iname, (struct sockaddr *)&this_pi_addr) != 0) { //
    close(sock_fd);
    return -1; // error messages are handled by the get_interface_ip function call
  }
  assert(this_pi_addr.sin_family == AF_INET); // We had better have found an IPv4 address

  this_pi_addr.sin_port = htons(port);

  Sockaddr_Info((struct sockaddr *)&this_pi_addr, buff, buff_size, true);
  logft(ALWAYS, "binding listening socket with info %s", buff);

  if (bind(sock_fd, (struct sockaddr *)&this_pi_addr, sizeof(this_pi_addr)) != 0) {
    logperrf("`bind` call failed");
    close(sock_fd);
    return -1;
  }
  logft(ALWAYS, "successfully bound socket");

  return sock_fd;
}

int parse_message(uint8_t *bs, size_t bs_sz, message_t *msg_out, const size_t max_msg_sz) {
  const size_t message_header_sz = sizeof(message_t); // returns the size of the fixed-length portion of message_t

  if (bs_sz <= message_header_sz) { // bytestring size is smaller than the `message_t` struct header
    logft(ERROR, "tried to parse a message bytestring, but it only contained %u bytes, whereas the `message_t` header is made up of %u bytes", bs_sz, message_header_sz);
    return -1;
  } else if (bs_sz > max_msg_sz) {
    logft(WARN, "received a bytestring larger than the `message_t` can hold");
    logft(WARN, "truncating message");
    bs_sz = max_msg_sz;
  }

  memcpy(msg_out, bs, bs_sz);
  return 0;
}


static int receive_message(int peer_fd, uint8_t *bs_buff, size_t bs_buff_sz, message_t *msg_out, const size_t max_msg_sz) {
  ssize_t bytes_received = recv(peer_fd, bs_buff, bs_buff_sz, 0);

  if (bytes_received < 0) {
    logperrf("`recv` call failed when receiving a message");
    return -1;
  } else if (bytes_received == 0) {
    logft(WARN, "peer closed the connection without sending a message");
    // TODO: memcpy some stuff like an invalid ID so that we know no message has been recieved in the part
    // of the program that calls this
    return 0;
  }
  logft(INFO, "received message bytestring of length %zd bytes", bytes_received);

  if (parse_message(bs_buff, bytes_received, msg_out, max_msg_sz) != 0) {
    logft(ERROR, "failed to parse the message");
    return -1;
  }
  logft(INFO, "message length: %d, message id: %d, message contents on next line:", msg_out->len, msg_out->id);
  logft(INFO, "%.*s", msg_out->len, msg_out->data);
  return 0;
}


void *Accept_Connections (void* arg) {
  logft(ALWAYS, "successfully created the `Accept_Connections` thread");
  int *sock_fd = (int *)arg;

  // `sizeof(message_t)` gives the size of the fixed length header of the message_t struct
  const size_t max_msg_sz = sizeof(message_t) + MAX_MESSAGE_LENGTH;

  size_t log_buff_sz = 128;
  size_t bs_buff_sz = max_msg_sz;
 
  char log_buff[log_buff_sz]; // for logging info
  uint8_t bs_buff[bs_buff_sz]; // bytestring buffer holds exactly 1 message

  // one malloc call to allocate a resuable buffer to store each message
  // if we receive a message of size larger than MAX_MESSAGE_LENGTH, then the message will be cut off
  message_t *m = malloc(max_msg_sz);
  if (!m) {
    logperrf("`malloc` call failed");
    logft(ERROR, "could not allocate space for the incoming messages");
    logft(ERROR, "giving up");
    return NULL;
  }

  int other_pi_fd;
  struct sockaddr_in other_pi_addr;
  socklen_t addr_len = sizeof(other_pi_addr);

  while (true) { //HACK: this thread just runs forever and cannot be gracefully shutdown
    other_pi_fd = accept(*sock_fd, (struct sockaddr *)&other_pi_addr, &addr_len);

    if (other_pi_fd == -1) {
      logperrf("`accept` call failed when trying to accept an incoming connection");
    }
    // log the peer's information
    Sockaddr_Info((struct sockaddr *)&other_pi_addr, log_buff, log_buff_sz, true);
    logft(INFO, "accepted connection");
    logft(INFO, "peer info is %s", log_buff);

    // accept the message
    if (receive_message(other_pi_fd, bs_buff, bs_buff_sz, m, max_msg_sz) != 0) {
      logft(ERROR, "failed to accept the message");
      continue;
    }
    logft(INFO, "successfully parsed the message");

    //TODO: process the received message
    Update_Displayed_Msg(m->data, m->len);

    // memset(m, 0, max_msg_sz); // not really necessary i think
  }

  logft(ALWAYS, "`Accept_Connections_thread` is cleaning up quitting"); //WARN: this never happens
  free(m);
  return NULL;
}
