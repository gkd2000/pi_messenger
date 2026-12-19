#include <sys/socket.h>
#include <stdlib.h>
#include <string.h>
#include <stdio.h>
#include <stdint.h>
#include <unistd.h>
#include <arpa/inet.h>

int port = 4666;
char *dest = "100.106.82.57";

struct __attribute__((packed)) message {
    uint32_t id;
    uint16_t len;
    char data[1024];
};

struct __attribute__((packed)) message_ack {
    uint32_t id;
    uint8_t ack;
};

struct message_ack *parse_ack(uint8_t *buff, size_t buff_size) {
  size_t ack_size = sizeof(struct message_ack);
  if (buff_size != ack_size) {
    return NULL;
  }

  struct message_ack *a = malloc(ack_size);
  if (!a) {
    return NULL;
  }

  memcpy(a, buff, ack_size);
  return a;
}

int main() {
    // 1. Create a TCP socket
    int sockfd = socket(AF_INET, SOCK_STREAM, 0);
    if (sockfd < 0) {
        perror("`socket` call failed");
        exit(EXIT_FAILURE);
    }

    // 2. Define the destination address
    struct sockaddr_in dest_addr = {0};
    dest_addr.sin_family = AF_INET;
    dest_addr.sin_port = htons(port); // Convert port to network byte order

    // Convert IP string to binary format
    if (inet_pton(AF_INET, dest, &dest_addr.sin_addr) <= 0) {
        perror("`inet_pton` call failed");
        close(sockfd);
        exit(EXIT_FAILURE);
    }

    // 3. Connect to the destination address
    if (connect(sockfd, (struct sockaddr *)&dest_addr, sizeof(dest_addr)) < 0) {
        perror("`connect` call failed");
        close(sockfd);
        exit(EXIT_FAILURE);
    }

    printf("connected successfully\n");

    uint8_t ack_buff[sizeof(struct message_ack)];

    char msg_str[] = "test message";
    size_t msg_size = sizeof(struct message) + sizeof(msg_str);
    struct message *msg = malloc(msg_size);
    if (msg) {
        msg->len = sizeof(msg_str);
        msg->id = 1;
        memcpy(msg->data, msg_str, sizeof(msg_str));

        send(sockfd, msg, msg_size, 0);
        free(msg);
    }

    ssize_t bytes_received = recv(sockfd, ack_buff, sizeof(ack_buff), 0);
    if (bytes_received < 0) {
      perror("`recv` call failed when receiving a message");
    }

    struct message_ack *m_ack = parse_ack(ack_buff, sizeof(ack_buff));
    printf("id: %u, ack: %u", m_ack->id, m_ack->ack);

    close(sockfd);
    return 0;
}
