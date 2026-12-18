#ifndef NETWORKING_H
#define NETWORKING_H

#include <netinet/in.h>

#define DEFAULT_PORT 30030
#define MAX_MESSAGE_LENGTH 1024

#define MSG_OK 0
#define MSG_NO_PROCESS 1
#define MSG_NO_DISPLAY 2

int init_socket(char *iname, int port_num);
const char* iptos(int af);
void print_socketaddr_info(struct sockaddr_in *addr);
void *accept_connections (void* arg);

#endif
