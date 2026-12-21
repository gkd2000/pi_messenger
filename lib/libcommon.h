/* Header file for library functions which are at the intersection of graphics and networking */
#ifndef LIBCOMMON_H
#define LIBCOMMON_H

/* Include libraries */
#include <sys/socket.h>
#include <netinet/in.h>
#include <assert.h>
#include <stdbool.h>
#include <logging.h>
#include <netdb.h>
#include <string.h>
#include <stdlib.h>
#include <arpa/inet.h>
#include <unistd.h>

/* Macro definitions */

/* Structures */
typedef struct __attribute__((packed)) message {
  uint32_t id;
  uint16_t len;
  char data[];
} message_t;

/* Function signatures */
int deliver_message(char *hostname, int port, message_t *m);
int sockaddr_info(struct sockaddr *addr, char *buff, size_t sz, bool port_data);

#endif