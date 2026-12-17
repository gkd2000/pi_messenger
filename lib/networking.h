#ifndef NETWORKING_H
#define NETWORKING_H

#include <netinet/in.h>

#define DEFAULT_PORT 30030

int init_socket(int protocol, char *iname, int port_num);
void print_socketaddr_info(struct sockaddr_in *addr);

#endif
