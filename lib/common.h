/* Header file for library functions which are at the intersection of graphics and networking */
#ifndef COMMON_H
#define COMMON_H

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
#define DEFAULT_PORT 30030
#define MAX_MESSAGE_LENGTH 1024

/* Structures */
typedef struct __attribute__((packed)) message {
  uint32_t id;
  uint16_t len;
  char data[];
} message_t;

/* Function signatures */
int Deliver_Message(char *hostname, int port, message_t *m);
int Sockaddr_Info(struct sockaddr *addr, char *buff, size_t sz, bool port_data);
void Update_Displayed_Msg(char *new_msg, int new_msg_len);

#endif