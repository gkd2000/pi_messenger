#include <unistd.h>
#include <stdlib.h>
#include <ncurses.h>
#include <string.h>
#include <panel.h>
#include <networking.h>
#include <logging.h>

#define COLOR_GRAY 16
#define MY_GREEN 17

extern char *other_pi_ts_name;
extern char *last_message_received; // BUG: reads/writes really need to be done with a mutex
extern WINDOW *log_win;
extern PANEL *log_panel;

// a wrapper for deliver_message that tries to ensure everything is OK and prints messages to a window
void send_message(WINDOW *m_win, char *hostname, int port, message_t *m) {
  if (deliver_message(hostname, port, m) == 0) {
    wprintw(m_win, "Message successfully sent!");
    wrefresh(m_win);

    noecho(); getch(); echo();

    curs_set(0);
    return;
  }
  wprintw(m_win, "Message failed to send. Check the log for info.");
  wrefresh(m_win);

  noecho(); getch(); echo();
  curs_set(0);

  // TODO: what do we do in this case?
}

void send_message_state(WINDOW *msg_win, PANEL *msg_panel) {
  show_panel(msg_panel); update_panels(); doupdate();
  mvwprintw(msg_win, 1, 0, "Start typing your message: ");
  curs_set(1);
  echo();
  update_panels();
  doupdate();

  char msg_buf[MAX_MESSAGE_LENGTH];
  char c_buf[1] = {0};
  wgetnstr(msg_win, msg_buf, sizeof(msg_buf) - 1);
  wprintw(msg_win, "You entered: %s\n\n", msg_buf);
  update_panels();
  doupdate();

  unsigned int failed_attempts = 0;
  while (c_buf[0] != 'y' && c_buf[0] != 'n') {
    if (failed_attempts == 0) {
      wprintw(msg_win, "Send it? [y/n] ");
    } else {
      wprintw(msg_win, "Please enter either y or n: ");
    }
    wrefresh(msg_win);

    echo();
    wgetnstr(msg_win, c_buf, 1);
    noecho();

    failed_attempts++;
  }

  if (c_buf[0] == 'n') { // if they cancel the message send, abort
    hide_panel(msg_panel);
    wclear(msg_win);
    hide_panel(msg_panel); update_panels(); doupdate();
    curs_set(0);
    update_panels(); doupdate();
    return;
  }

  const size_t msg_len = strlen(msg_buf);
  message_t *msg = malloc(sizeof(message_t) + msg_len * sizeof(char));
  if (!msg) {
    logperrf("`malloc` call failed");
    logft(ERROR, "abandoning message send");
  }

  msg->id = 0;
  msg->len = msg_len;
  memcpy(msg->data, msg_buf, msg->len);

  // WARN: default port hardcoded in, but this is probably ideal
  // even better would be to use make the deliver_message function not take in these parameters in the first place
  send_message(msg_win, other_pi_ts_name, DEFAULT_PORT, msg);
  free(msg);

  wclear(msg_win);
  hide_panel(msg_panel); update_panels(); doupdate();
}

void main_loop(PANEL *main_panel) {
  int x, y;
  getmaxyx(stdscr, y, x);
  char *text = "Welcome! Press space to start sending a message :)\n";
  mvprintw(y/2, (x - strlen(text))/2, "%s", text);
  update_panels(); doupdate();

  WINDOW *msg_win = newwin(y / 2, x, y / 2 + 2, 0);
  scrollok(msg_win, TRUE); // Allow scrolling if text overflows
  PANEL *msg_panel = new_panel(msg_win);
  hide_panel(msg_panel);

  while (1) { //HACK: this never ends and so the program can not be gracefully ended
    noecho();
    char c = getch();
    switch (c) {
      case 'l':
        show_panel(log_panel);
        logft(INFO, "show `log_panel`");
        update_panels(); doupdate();
        char c2 = getch();
        while (c2 /= 'l') { // press 'l' again to close the log panel
          c2 = getchar();
        }
        hide_panel(log_panel);
        logft(INFO, "hide `log_panel`");
        update_panels(); doupdate();
        break;
      case ' ':
        send_message_state(msg_win, msg_panel);
        break;
      default:
        break;
    };
  }
}

void DisplayText(PANEL *main_panel) {
  // 1. Check and start color support
  if (!has_colors()) {
    endwin();
    printf("Terminal does not support colors.\n");
    return;
  }
  start_color();

  // 2. Define a color pair: (pair_id, foreground, background)
  init_pair(1, COLOR_WHITE, COLOR_BLUE);

  // 4. Apply the color pair to the entire window background
  refresh();
  bkgd(COLOR_PAIR(1));

  // Add a border and text (they will inherit the window's colors)
  main_loop(main_panel);

  //WARN: everything below this line never happens
  getch();
  curs_set(0);
  delwin(log_win);
  delwin(stdscr);
  endwin();
}
