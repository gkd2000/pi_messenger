#include <ncurses.h>
#include <string.h>
#include <panel.h>

#define COLOR_GRAY 16
#define MY_GREEN 17

void DisplayText(char *str) {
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
  char *text = "Welcome! Press any key to start sending a message :)\n";
  mvprintw(y / 2, (x - strlen(text)) / 2, text);

  // Refresh stdscr first, then the custom window
  refresh();

  getch();

  WINDOW *win = newwin(y / 2, x, y / 2, 0);
  PANEL *panel = new_panel(win);
  bool panel_hidden = FALSE;
  show_panel(panel);
  update_panels();
  doupdate();
  mvwprintw(win, 1, 0, "Start typing your message: ");
  curs_set(1);
  refresh();
  wrefresh(win);

  char msg_buf[100];
  wgetnstr(win, msg_buf, sizeof(msg_buf) - 1);
  wprintw(win, "You entered: %s\n\nSend it? [y/n]", msg_buf);
  refresh();
  wrefresh(win);

  getch();

  delwin(win);
  endwin();
}