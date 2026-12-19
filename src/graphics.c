#include <unistd.h>
#include <stdlib.h>
#include <ncurses.h>
#include <string.h>
#include <panel.h>
#include "../lib/networking.h"
#include "../lib/logging.h"

#define COLOR_GRAY 16
#define MY_GREEN 17

extern char *other_pi_ts_name;
extern char *last_message_received; // BUG: reads/writes really need to be done with a mutex

void DisplayText() {
  initscr();
  cbreak();
  echo();
  keypad(stdscr, TRUE); // Enable number/arrow keys for stdscr
  curs_set(0);

  // 1. Check and start color support
  if (!has_colors()) {
    endwin();
    printf("Terminal does not support colors.\n");
    return;
  }
  start_color();

  // 2. Define a color pair: (pair_id, foreground, background)
  init_pair(1, COLOR_WHITE, COLOR_BLUE);

  // 3. Create a new window: (height, width, start_y, start_x)
  int x, y;
  getmaxyx(stdscr, y, x);

  // 4. Apply the color pair to the entire window background
  refresh();
  bkgd(COLOR_PAIR(1));

  // Add a border and text (they will inherit the window's colors)
  const char *text = "Welcome! Press any key to start sending a message :)\n";
  mvaddstr(y / 2, (x - strlen(text)) / 2, text);

  // Refresh stdscr first, then the custom window
  refresh();

  noecho(); // this prevents `getch` from actually printing the chars it gets
  getch();
  echo(); // now it shows them again

  WINDOW *win = newwin(y / 2, x, y / 2, 0);
  PANEL *panel = new_panel(win);
  bool panel_hidden = FALSE; // NOTE: it seems this can be queried with panel_hidden(panel)
  show_panel(panel);
  update_panels();
  doupdate();
  mvwprintw(win, 1, 0, "Start typing your message: ");
  curs_set(1);
  refresh();
  wrefresh(win);

  char msg_buf[MAX_MESSAGE_LENGTH];
  char char_buf[1];
  wgetnstr(win, msg_buf, sizeof(msg_buf) - 1);
  wprintw(win, "You entered: %s\n\n", msg_buf);
  // refresh(); //NOTE: only need to refresh the window we made
  wrefresh(win);

  unsigned int failed_attempts = 0;
  while (char_buf[0] != 'y' && char_buf[0] != 'n') {
    if (failed_attempts == 0) {
      wprintw(win, "Send it? [y/n] ");
    } else {
      wprintw(win, "Please enter either y or n: ");
    }
    wrefresh(win);
    wgetnstr(win, char_buf, 1);
    failed_attempts++;
  }

  if (char_buf[0] == 'n') { // if they cancel the message send, abort
    hide_panel(panel);
    curs_set(0);
    update_panels();
    doupdate();
    refresh();
    getch();
    delwin(win);
    endwin();
  }

  // send message code here. in the future, should probably send a message using the send message wrapper

  const size_t msg_len = strlen(msg_buf);
  message_t *msg = malloc(sizeof(message_t) + msg_len * sizeof(char));
  if (!msg) {
    logperrf("`malloc` call failed");
    logft(ERROR, "abandoning message send");
  }

  msg->id = 0;
  msg->len = msg_len;
  memcpy(msg->data, msg_buf, msg->len);

  // BUG: this prints a bunch of horribly formatted garbage to the panel
  send_message(other_pi_ts_name, DEFAULT_PORT, msg); // WARN: default port hardcoded in, but this is probably ideal
  free(msg);

  getch();
  curs_set(0);
  delwin(win);
  endwin();
}
