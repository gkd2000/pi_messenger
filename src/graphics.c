#include <unistd.h>
#include <stdlib.h>
#include <ncurses.h>
#include <string.h>
#include <panel.h>
#include <graphics.h>
#include <networking.h>

#define COLOR_GRAY 16
#define MY_GREEN 17
#define DEFAULT_PORT 30030
#define ERROR 1

char Displayed_Msg[MAX_MESSAGE_LENGTH] = {};

extern char *other_pi_ts_name;

/* Internal function prototypes */
static void show_prompt_window(WINDOW *prompt_win, PANEL *ui_panel);
static void show_msg_display(char *msg, PANEL *ui_panel, PANEL *log_panel);
static int get_user_msg(WINDOW *prompt_win, char *msg, int max_msg_sz);
static void graphics_loop(WINDOW *ui_win, PANEL *ui_panel,
                          WINDOW *log_win, PANEL *log_panel);
static void show_log_window(PANEL *log_panel);
static void build_and_send_message(WINDOW *m_win, char *hostname, int port, char *msg_text);
static void reset_prompt_window(WINDOW *prompt_win);
static char collect_chars(WINDOW *ui_window, char *msg_buf, int msg_buf_sz);

// Stub. should maybe go in a common library function
void log_window_setup(){;}

// Take in log window, initialize stdscr and the panels
void Start_Graphics(WINDOW *log_win, PANEL *log_panel) {
  // initscr();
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

  // Set up a window that takes up the bottom half of the screen, for message input
  WINDOW *ui_win = newwin(LINES / 2, COLS, LINES / 2, 0);
  keypad(ui_win, TRUE);
  PANEL *ui_panel = new_panel(ui_win);

  // Display a generic message
  char *displayed_msg = "Welcome! Press space key to start sending a message :)\n";
  show_msg_display(displayed_msg, ui_panel, log_panel);
  strncpy (Displayed_Msg, displayed_msg, strlen(displayed_msg));

  graphics_loop(ui_win, ui_panel, log_win, log_panel);

  delwin(ui_win);
  endwin();
}

static void graphics_loop(WINDOW *ui_win, PANEL *ui_panel,
                          WINDOW *log_win, PANEL *log_panel) {
  char c;
  char input_msg[MAX_MESSAGE_LENGTH];
  bool logs_visible = FALSE;
  int ui_received = NO_USER_INPUT;

  while (true) {
    c = getch();
    if (c == 'q' || c == 'Q') {
      break;
    }
    if (c == ' ') {
      show_prompt_window(ui_win, ui_panel);
      ui_received = get_user_msg(ui_win, input_msg, sizeof(input_msg));
      if (ui_received == NO_USER_INPUT) {
        // Exit from message prompt
        show_msg_display(Displayed_Msg, ui_panel, log_panel);
      } else {
        build_and_send_message(ui_win, other_pi_ts_name, DEFAULT_PORT, input_msg);
        show_msg_display(Displayed_Msg, ui_panel, log_panel);
      }
    } else if (c == 'l' || c == 'L') {
      logs_visible ? show_msg_display(Displayed_Msg, ui_panel, log_panel)
                   : show_log_window(log_panel);
      logs_visible = !logs_visible;
    }
  }
}

// TODO: Move deliver_message to libcommon
static void build_and_send_message(WINDOW *m_win, char *hostname, int port, char *msg_text) {
  // Turn the message text into a message_t struct
  FILE *log_file = fopen("log.txt", "a");
  fprintf(log_file, "build_and_send_message\n");
  const size_t msg_len = strlen(msg_text);
  // Get a newline in there
  wprintw(m_win, "\n");
  message_t *msg = malloc(sizeof(message_t) + msg_len * sizeof(char));
  if (!msg) {
    // TODO: ask Vincent if we need this
    // logperrf("`malloc` call failed");
    // logft(ERROR, "abandoning message send");
    wprintw(m_win, "Failed to allocate memory for the message (something is catastrophically wrong).");
    update_panels();
    doupdate();
    fprintf(log_file, "malloc fail\n");
  }
  fprintf(log_file, "malloc success\n");
  fflush(log_file);

  if (deliver_message(hostname, port, msg) == 0) {
    fprintf(log_file, "deliver_message success\n");
    wprintw(m_win, "Message successfully sent! Press any key to continue.");
  } else {
    fprintf(log_file, "deliver_message fail\n");
    // TODO: what do we do in this case?
    wprintw(m_win, "Message failed to send. Check the log for info. Press any key to continue.");
  }
  fflush(log_file);

  update_panels();
  doupdate();
  noecho(); getch(); echo();
  curs_set(0);
  fclose(log_file);
}

static void show_log_window(PANEL *log_panel) {
  // Move the message down so that it is still visible and centered in stdscr
  erase();
  mvprintw(LINES * 3 / 4, (COLS - strlen(Displayed_Msg)) / 2, Displayed_Msg);

  // Show the log panel
  show_panel(log_panel);
  update_panels();
  doupdate();
}

static void show_msg_display(char *msg, PANEL *ui_panel, PANEL *log_panel) {
  char *instructions1 = "Press 'l' to hide/show logs";
  char *instructions2 = "Press 'q' to quit";
  erase();
  // refresh();
  noecho();
  curs_set(0);
  bkgd(COLOR_PAIR(1));
  hide_panel(ui_panel);
  hide_panel(log_panel);

  mvprintw(LINES / 2, (COLS - strlen(msg)) / 2, msg);
  mvprintw(LINES - 2, 0, instructions1);
  mvprintw(LINES - 1, 0, instructions2);

  // Refresh stdscr
  update_panels();
  doupdate();
}

// Shows the ui_panel for user input and moves the existing message up so it is
// still visible
static void show_prompt_window(WINDOW *prompt_win, PANEL *ui_panel) {
  // Prompt for message in new window
  // mvwprintw(prompt_win, 1, 0, "Start typing your message. Press esc to exit: ");
  curs_set(1);

  // Move the message up so that it is still visible and centered in stdscr
  erase();
  mvprintw(LINES / 4, (COLS - strlen(Displayed_Msg)) / 2, Displayed_Msg);

  reset_prompt_window(prompt_win);
  show_panel(ui_panel);
  update_panels();
  doupdate();
}

// Resets the prompt window to just display the message prompt, e.g. after the user has
// answered "N" to the "send message?" prompt. Assumes the panel is already displayed
static void reset_prompt_window(WINDOW *prompt_win) {
  werase(prompt_win);
  mvwprintw(prompt_win, 1, 0, "Start typing your message. Press esc to exit: ");
  update_panels();
  doupdate();
}

static int get_user_msg(WINDOW *prompt_win, char *msg, int max_msg_sz) {
  char confirm_char;
  char candidate_msg[MAX_MESSAGE_LENGTH];

  // Listen for a single character so that the user may escape out of the prompt
  // without pressing enter, which is not intuitive. Stitch the actual input string
  // back together, if one was given.
  while (collect_chars(prompt_win, candidate_msg, sizeof(candidate_msg)) != KEY_ESC) {
    wprintw(prompt_win, "\nYou entered: %s\nSend it? [y/n] ", candidate_msg);
    update_panels();
    doupdate();
    confirm_char = wgetch(prompt_win);
    while (confirm_char != 'y' && confirm_char != 'Y' &&
           confirm_char != 'n' && confirm_char != 'N' &&
           confirm_char != KEY_ESC) {
      wprintw(prompt_win, "\nPlease enter y or n: ");
      update_panels();
      doupdate();
    }

    switch(confirm_char) {
      case 'y':
      case 'Y':
        strncpy (msg, candidate_msg, max_msg_sz);
        return NEW_USER_INPUT;
      case 'n':
      case 'N':
        reset_prompt_window(prompt_win);
        break;
      case KEY_ESC:
        return NO_USER_INPUT;
    }
  }

  return NO_USER_INPUT;
}

static char collect_chars(WINDOW *ui_window, char *msg_buf, int msg_buf_sz) {
  int cur_sz = 0;
  char c;
  while ((c = wgetch(ui_window)) != KEY_ESC && c != '\n' && cur_sz < msg_buf_sz) {
    msg_buf[cur_sz++] = c;
  }

  if (cur_sz == msg_buf_sz) {
    msg_buf[msg_buf_sz - 1] = '\0';
  } else {
    msg_buf[cur_sz] = '\0';
  }

  // Return the last character read
  return c;
}
