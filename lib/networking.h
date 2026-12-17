#ifndef NETWORKING_H
#define NETWORKING_H

#include <netinet/in.h>

#define DEFAULT_PORT 30030

int init_socket(char *iname, int port_num);
const char* iptos(int af);
void print_socketaddr_info(struct sockaddr_in *addr);

#endif
