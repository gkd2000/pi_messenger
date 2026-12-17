#include <stdio.h>
#include <unistd.h>
#include "../lib/networking.h"

int main () {
  int sock_fd = init_socket();
  if (sock_fd == -1) {
    perror("Failure initializing the socket for the other Pi to connect to.");
  }

  printf("socket opened with file descriptor: %d", sock_fd);
  close(sock_fd);
  return 0;
}
