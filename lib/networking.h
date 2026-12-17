#ifndef NETWORKING_H
#define NETWORKING_H

#define SOCKET_PORT 3030

int init_socket();
void print_socketaddr_info(struct sockaddr_in *addr);

#endif
