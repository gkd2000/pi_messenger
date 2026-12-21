/* Header file for networking functions */
#ifndef NETWORKING_H
#define NETWORKING_H

/* Include libraries */
#include <common.h>
#include <stddef.h>
#include <ifaddrs.h>
#include <netinet/in.h>

/* Macro definitions */
#define MSG_OK 0
#define MSG_NO_PROCESS 1
#define MSG_NO_DISPLAY 2

/* Function signatures */
int Init_Listening_Socket(char *iname, int port);
const char* Iptos(int af);
void *Accept_Connections (void* arg);

#endif
