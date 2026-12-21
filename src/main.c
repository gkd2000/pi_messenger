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
#include <ncurses.h>
#include <panel.h>
#include <time.h>

unsigned int verbosity = WARN; // global variable so logging.c can see it and decide what messages to print. set by a flag
WINDOW *log_win = NULL; // the window we should print log messages to
PANEL *log_panel = NULL; // panel to change its visibility
char *other_pi_ts_name = NULL; // the tailscale name for the other pi, so we know who to send to. set by a flag
char *last_message_received = NULL; // will have size MAX_MESSAGE_LENGTH
char last_message_sent[MAX_MESSAGE_LENGTH];

// BUG:: no mutex for last_message_received, causing undefined behavior
static pthread_cond_t stop_cond = PTHREAD_COND_INITIALIZER;
static bool should_stop = false;

int wrangle_flags(int argc, char* argv[], char **iname, int *pn, int* protocol) {
  char *flags = "i:h:v";
  int opt;

  // set defaults; the required flags are set to garbage data
  *iname = NULL;
  *pn = DEFAULT_PORT; // defined in networking.h
  *protocol = AF_INET;

  while ((opt = getopt(argc, argv, flags)) != -1) {
    switch (opt) {
      case 'i':
        *iname = optarg;
        break;
      case 'h':
        other_pi_ts_name = optarg;
        break;
      case 'v':
        verbosity = INFO; // verbose means all logs are printed
        break;
      default:
        fprintf(stderr, "Usage: -i interface_name -h other_pi_ts_name [-v]\n");
        return -1;
    }
  }

  // check to make sure the required flags were actually passed
  if (*iname == NULL) {
    fprintf(stderr, "Usage: -i interface_name -h other_pi_ts_name [-v]\n");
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

int main (int argc, char *argv[]) {
  char *interface_name;
  int port_num;
  int protocol; // will be set to IPv4, but could add IPv6 support at some pointa

  // parse the flags
  if (wrangle_flags(argc, argv, &interface_name, &port_num, &protocol) == -1) {
    return -1;
  }
  FILE *logFile = fopen("/Users/gracedavis/Desktop/pi_messenger/log.txt", "w");
  fprintf(logFile, "flags wrangled\n");

  initscr();
  fprintf(logFile, "initscr()\n");
  PANEL *main_panel = new_panel(stdscr); // create a panel for stdscrn; future panels will be on top of this one
  log_win = newwin(LINES / 2, COLS, 0, 0); // set the log window
  scrollok(log_win, TRUE); // allow scrolling if text overflows
  log_panel = new_panel(log_win);
  set_log_win(log_win); // print logs to the log window
  update_panels();
  doupdate();
  cbreak();
  echo();
  keypad(stdscr, TRUE); // Enable number/arrow keys for stdscr
  curs_set(1);
  fprintf(logFile, "log window setup\n");

  logft(ALWAYS, "program started and flags parsed");
  logft(ALWAYS, "interface name: %s", interface_name);
  logft(ALWAYS, "protocol: %s", iptos(protocol));
  logft(ALWAYS, "port number: %d", port_num);
  logft(ALWAYS, "verbosity: %u", verbosity);

  int listening_sock_fd = init_listening_socket(interface_name, port_num);
  if (listening_sock_fd == -1) {
    fprintf(logFile, "listening socket failed\n");
    logft(ERROR, "failed to intialize the socket. Giving up...");
    delwin(log_win);
    endwin();
    return -1;
  }
  fprintf(logFile, "listening socket created\n");

  logft(INFO, "listening socket file descriptor: %d", listening_sock_fd);
  listen(listening_sock_fd, 1); // only 1 other pi will connect to the pi on this port

  last_message_received = malloc(MAX_MESSAGE_LENGTH); // buffer to hold the last received message
  if (!last_message_received) {
    logperrf("`malloc` call failed");
    logft(ERROR, "failed to allocate memory for the last message received");
    logft(ERROR, "giving up");
  }
  logft(INFO, "allocated memory for the last message received");

  sigset_t set;
  sigemptyset(&set);
  sigaddset(&set, SIGINT);
  // when Ctrl+C is pressed, other threads won't respond; they inhert the behavior set here
  pthread_sigmask(SIG_BLOCK, &set, NULL);

  pthread_t accept_connections_tid;

  logft(ALWAYS, "creating new thread to accept incoming connections on the socket...");
  if (pthread_create(&accept_connections_tid, NULL, accept_connections, &listening_sock_fd) != 0) {
    logperrf("`pthread_create` call failed");
    return -1;
  }

  sigdelset(&set, SIGINT);
  pthread_sigmask(SIG_SETMASK, &set, NULL); // now we want to see SIGINT again

  struct timespec ts;
  ts.tv_sec = 0;
  ts.tv_nsec = 10000000;
  nanosleep(&ts, NULL); // sleep for 10ms
  wprintw(log_win, "Press any key to continue..."); // just for testing purposes
  update_panels();
  doupdate();

  noecho();
  getch();
  echo();
  wprintw(log_win, "\n"); // just for testing purposes
  update_panels();
  doupdate();
  curs_set(0);

  clear();
  update_panels();
  doupdate();

  top_panel(main_panel); // make the main panel lie on the top of the panel stack
  hide_panel(log_panel);
  update_panels();
  doupdate();

  update_panels();
  doupdate();
  getch();

  Start_Graphics(log_win, log_panel); // start the ncurses screen
  getch();
 
  // pthread_join blocks until the thread terminates
  // if we have a thread to intercept SIGINT, then we could force the thread(s) to close and run whatever
  // code comes after this
  pthread_join(accept_connections_tid, NULL);

  logft(INFO, "cleaning up");
  close(listening_sock_fd);
  fclose(logFile);
  return 0;
}
