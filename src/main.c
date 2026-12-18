#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <getopt.h>
#include <sys/socket.h>
#include <pthread.h>
#include "../lib/logging.h"
#include "../lib/networking.h"

int verbosity = WARN; // global variable so logging.c can see it and decide what messages to print

int wrangle_options(int argc, char* argv[], char **iname, int *pn, int* protocol) {
  char *flags = "i:p:v";
  int opt;

  // set defaults; the required flags are set to garbage data
  *iname = NULL;
  *pn = DEFAULT_PORT; // defined in networking.h
  *protocol = AF_INET;

  while ((opt = getopt(argc, argv, flags)) != -1) {
    switch (opt) {
      case 'i':
        *iname = optarg;
        break;
      case 'p':
        int pn_int = atoi(optarg);
        if (pn_int == 0) {
          fprintf(stderr, "Failed to parse the port number (or port 0 was chosen, which is invalid)");
          return -1;
        }
        if (pn_int < 1024 || pn_int > 65535) {
          fprintf(stderr, "Please choose a port between 1024 and 65535 (inclusive)");
          return -1;
        }
        *pn = pn_int;
        break;
      case 'v':
        verbosity = INFO; // verbose means all logs are printed
        break;
      default:
        fprintf(stderr, "Usage: -i interface_name -p port_number");
        return -1;
    }
  }

  // check to make sure the required flags were actually passed
  if (*iname == NULL) {
    fprintf(stderr, "Usage: -i interface_name [-p port_number (default: 30030)]");
    return -1;
  }

  return 0;
}

int main (int argc, char *argv[]) {
  char *interface_name;
  int port_num;
  int protocol; // will be set to IPv4, but could add IPv6 support at some point

  if (wrangle_options(argc, argv, &interface_name, &port_num, &protocol) == -1) {
    return -1;
  }

  logft(INFO, "program started and flags parsed");
  logft(INFO, "(flags) interface name: %s, protocol: %s, port number: %d", interface_name, iptos(protocol), port_num);

  int listening_sock_fd = init_socket(interface_name, port_num);
  if (listening_sock_fd == -1) {
    logft(ERROR, "failed to intialize the socket. Giving up...");
    return -1;
  }

  logft(INFO, "listening socket file descriptor: %d", listening_sock_fd);
  listen(listening_sock_fd, 1); // only 1 other pi will connect to the pi on this port

  logft(INFO, "calling `accept_connections` to accept incoming connections on the socket...");

  pthread_t accepting_thread_id;

  if (pthread_create(&accepting_thread_id, NULL, accept_connections, &listening_sock_fd) != 0) {
    logperrf("`pthread_create` call failed");
    return -1;
  }

  while (1) {
    continue;
  }

  close(listening_sock_fd);
  return 0;
}
