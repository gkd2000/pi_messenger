#ifndef NETWORKING_H
#define NETWORKING_H

#include <netinet/in.h>
#include <stdbool.h>

#define DEFAULT_PORT 30030
#define MAX_MESSAGE_LENGTH 1024

#define MSG_OK 0
#define MSG_NO_PROCESS 1
#define MSG_NO_DISPLAY 2

typedef struct __attribute__((packed)) message {
  uint32_t id;
  uint16_t len;
  char data[];
} message_t;

size_t get_message_size(message_t *m);
int init_listening_socket(char *iname, int port);
const char* iptos(int af);
int sockaddr_info(struct sockaddr *addr, char *buff, size_t sz, bool port_data);
int receive_message(int peer_fd, uint8_t *bs, size_t bs_sz, message_t *msg_out, const size_t max_msg_sz);
int ack_message(int peer_fd, uint16_t m_id, uint8_t ack);
void *accept_connections (void* arg);
int deliver_message(char *hostname, int port, message_t *msg);

#endif
