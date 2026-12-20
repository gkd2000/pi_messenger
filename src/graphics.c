#include <ncurses.h>
#include <string.h>
#include <panel.h>
#include <graphics.h>

#define COLOR_GRAY 16
#define MY_GREEN 17

/* Internal function prototypes */
static void show_prompt_window(char *cur_msg, WINDOW *prompt_win, PANEL *panel);
static void draw_msg_display_no_prompt(char *msg, PANEL *panel);
static int handle_user_msg(WINDOW *prompt_win, char *msg, int max_msg_sz);

void DisplayText(char *str) {
  initscr();
  cbreak();
  echo();
  keypad(stdscr, TRUE); // Enable number/arrow keys for stdscr
  curs_set(0); // Make cursor invisible (we will show it only when getting input)

  // Set up colors
  if (!has_colors()) {
      endwin();
      printf("Terminal does not support colors.\n");
      return;
  }
  start_color();

  // Define the foreground and background color pair, apply it to the entire screen background
  init_pair(1, COLOR_WHITE, COLOR_BLUE);

  // Set up a window that takes up the bottom half of the screen
  WINDOW *win = newwin(LINES / 2, COLS, LINES / 2, 0);
  PANEL *panel = new_panel(win);

  // Display a generic message if none was given, or the input message if one was
  char *displayed_msg;
  if (str) {
    displayed_msg = str;
  } else {
    displayed_msg = "Welcome! Press any key to start sending a message :)\nMessages you receive will appear here";
  }
  draw_msg_display_no_prompt(displayed_msg, panel);

  // Block until any key is pressed
  getch();

  // Draw a window to prompt for input
  show_prompt_window(displayed_msg, win, panel);

  char msg_buf[100];
  handle_user_msg(win, msg_buf, sizeof(msg_buf));

  // char msg_buf[100];
  // wgetnstr(win, msg_buf, sizeof(msg_buf) - 1);
  // wprintw(win, "\nYou entered: %s\nSend it? [y/n] ", msg_buf);
  // refresh();
  // wrefresh(win);

  // wgetch(win);

  draw_msg_display_no_prompt(msg_buf, panel);

  // hide_panel(panel);
  // curs_set(0);
  // update_panels();
  // doupdate();


  getch();

  delwin(win);
  endwin();
}

static void draw_msg_display_no_prompt(char *msg, PANEL *panel) {
  erase();
  refresh();
  curs_set(0);
  bkgd(COLOR_PAIR(1));
  hide_panel(panel);
  update_panels();
  doupdate();

  mvprintw(LINES / 2, (COLS - strlen(msg)) / 2, msg);

  // Refresh stdscr
  refresh();
}

// Shows the panel for user input and moves the existing message up so it is
// still visible
static void show_prompt_window(char *cur_msg, WINDOW *prompt_win, PANEL *panel) {
  // Prompt for message in new window
  mvwprintw(prompt_win, 1, 0, "Start typing your message: ");
  curs_set(1);

  // Move the message up so that it is still visible in stdscr
  erase();
  mvprintw(LINES / 4, (COLS - strlen(cur_msg)) / 2, cur_msg);

  show_panel(panel);
  update_panels();
  doupdate();
}

// Resets the prompt window to just display the message prompt, e.g. after the user has
// answered "N" to the "send message?" prompt. Assumes the panel is already displayed
static void reset_prompt_window(WINDOW *prompt_win) {
  werase(prompt_win);
  mvwprintw(prompt_win, 1, 0, "Start typing your message: ");
  refresh();
  wrefresh(prompt_win);
}

static int handle_user_msg(WINDOW *prompt_win, char *msg, int max_msg_sz) {
  char confirm_char;
  char candidate_msg[100];

  while((confirm_char = wgetch(prompt_win)) != KEY_ESC) {
    wgetnstr(prompt_win, candidate_msg, sizeof(candidate_msg) - 1);
    wprintw(prompt_win, "\nYou entered: %s\nSend it? [y/n] ", candidate_msg);
    refresh();
    wrefresh(prompt_win);
    if (confirm_char == 'y' || confirm_char == 'Y') {
      strncpy (msg, candidate_msg, max_msg_sz);
      return NEW_USER_INPUT;
    } else if (confirm_char == 'n' || confirm_char == 'N') {
      reset_prompt_window(prompt_win);
    }
  }
}
