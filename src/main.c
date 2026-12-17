#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <getopt.h>
#include <sys/socket.h>
#include "../lib/logging.h"
#include "../lib/networking.h"

int verbosity = WARN; // global variable so logging.c can see it and decide what messages to print

int wrangle_options(int argc, char* argv[], char **iname, int *pn, int* protocol) {
  char *flags = "i:p:v6";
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
      case '6':
        *protocol = AF_INET6;
        break;
      case 'v':
        verbosity = INFO; // verbose means all logs are printed
        break;
      default:
        fprintf(stderr, "Usage: -i interface_name -p port_number [-6]");
        return -1;
    }
  }

  // check to make sure the required flags were actually passed
  if (*iname == NULL) {
    fprintf(stderr, "Usage: -i interface_name [-p port_number (default: 30030)] [-6]");
    return -1;
  }

  return 0;
}

int main (int argc, char *argv[]) {
  char *interface_name;
  int port_num;
  int protocol;

  if (wrangle_options(argc, argv, &interface_name, &port_num, &protocol) == -1) {
    return -1;
  }

  logm(INFO, "[INITIAL CONFIGURATION DETAILS]\n  Interface name: %s\n  Protocol: %d\n  Port number: %d", interface_name, protocol, port_num);

  int sock_fd = init_socket(protocol, interface_name, port_num);
  if (sock_fd == -1) {
    logm(ERROR, "Failed to intialize the socket. Giving up...");
    return -1;
  }

  logm(INFO, "Socket opened with file descriptor: %d", sock_fd);

  close(sock_fd);
  return 0;
}
