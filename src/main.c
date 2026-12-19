#include <stdio.h>
#include <graphics.h>
#include <stdlib.h>
#include <stdbool.h>
#include <string.h>
#include <unistd.h>
// #include <getopt.h>
#include <sys/socket.h>
#include <pthread.h>
#include <signal.h>
#include <logging.h>
#include <networking.h>

int verbosity = WARN; // global variable so logging.c can see it and decide what messages to print

static pthread_cond_t stop_cond = PTHREAD_COND_INITIALIZER;
static bool should_stop = false;

char* this_pi_hostname = "vesC.tail49bb1d.ts.net";
char* other_pi_hostname = "vesc.tail49bb1d.ts.net";

int wrangle_options(int argc, char* argv[], char **iname, int *pn, int* protocol) {
  char *flags = "i:p:v";
  int opt;
  int pn_int; // Declared here so that C does not complain about declaration of variable as first expression in a case

  // set defaults; the required flags are set to garbage data
  *iname = NULL;
  *pn = DEFAULT_PORT; // defined in networking.h
  *protocol = AF_INET;

  while ((opt = getopt(argc, argv, flags)) != -1) {
    switch (opt) {
      case 'i':
        *iname = optarg;
        break;
      case 'p':
        pn_int = atoi(optarg);
        if (pn_int == 0) {
          fprintf(stderr, "Failed to parse the port number (or port 0 was chosen, which is invalid)");
          return -1;
        }
        if (pn_int < 1024 || pn_int > 65535) {
          fprintf(stderr, "Please choose a port between 1024 and 65535 (inclusive)");
          return -1;
        }
        *pn = pn_int;
        break;
      case 'v':
        verbosity = INFO; // verbose means all logs are printed
        break;
      default:
        fprintf(stderr, "Usage: -i interface_name -p port_number");
        return -1;
    }
  }

  // check to make sure the required flags were actually passed
  if (*iname == NULL) {
    fprintf(stderr, "Usage: -i interface_name [-p port_number (default: 30030)]");
    return -1;
  }

  return 0;
}

// this is a worker thread that listens for SIGINT (e.g., from Ctrl+C) and tells all other threads to clean up and stop
// currently it is not used
void *sigint_thread(void *arg) {
  sigset_t *set = (sigset_t *)arg;
  int sig;

  // waits until the SIGINT signal arrives
  if (sigwait(set, &sig) == 0) {
      should_stop = true;
      pthread_cond_broadcast(&stop_cond); // broadcast to all threads that they should stop
  }
  return NULL;
}

void send_message_loop () {
  unsigned int i = 0;
  while (true) {
    char buff[1024];
    printf("enter a message to send: ");
    fgets(buff, sizeof(buff), stdin);

    printf("entered: %s", buff);
    printf("sending...\n");

    size_t input_len = strlen(buff);
    message_t m = {0};
    m.id = i;
    m.len = input_len;
    memcpy(m.data, buff, input_len);

    send_message(other_pi_hostname, DEFAULT_PORT, &m);
    i++;
    sleep(1);
  }
}

int main (int argc, char *argv[]) {

  DisplayText("hello, world!");
  // char *interface_name;
  // int port_num;
  // int protocol; // will be set to IPv4, but could add IPv6 support at some point

  // if (wrangle_options(argc, argv, &interface_name, &port_num, &protocol) == -1) {
  //   return -1;
  // }

  // logft(INFO, "program started and flags parsed");
  // logft(INFO, "(flags) interface name: %s, protocol: %s, port number: %d", interface_name, iptos(protocol), port_num);

  // int listening_sock_fd = init_listening_socket(interface_name, port_num);
  // if (listening_sock_fd == -1) {
  //   logft(ERROR, "failed to intialize the socket. Giving up...");
  //   return -1;
  // }

  // logft(INFO, "listening socket file descriptor: %d", listening_sock_fd);
  // listen(listening_sock_fd, 1); // only 1 other pi will connect to the pi on this port
  
  // sigset_t set;
  // sigemptyset(&set);
  // sigaddset(&set, SIGINT);
  // // when Ctrl+C is pressed, other threads won't respond; they inhert the behavior set here
  // pthread_sigmask(SIG_BLOCK, &set, NULL);

  // pthread_t accept_connections_tid;

  // logft(INFO, "creating new thread to accept incoming connections on the socket...");
  // if (pthread_create(&accept_connections_tid, NULL, accept_connections, &listening_sock_fd) != 0) {
  //   logperrf("`pthread_create` call failed");
  //   return -1;
  // }

  // sigdelset(&set, SIGINT);
  // pthread_sigmask(SIG_SETMASK, &set, NULL); // now we want to see SIGINT again

  // sleep(1);
  // send_message_loop(); // for testing purposes for now
 
  // // pthread_join blocks until the thread terminates
  // // if we have a thread to intercept SIGINT, then we could force the thread(s) to close and run whatever
  // // code comes after this
  // pthread_join(accept_connections_tid, NULL);

  // logft(INFO, "cleaning up");
  // close(listening_sock_fd);
  return 0;
}
