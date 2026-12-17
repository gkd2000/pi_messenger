#include <stdio.h>
#include "../lib/networking.h"
int main () {
  if (init_socket() == -1) {
    perror("Failure initializing the socket for the other Pi to connect to.");
  }

  printf("socket opened!");
}
