#include <graphics.h>

#define MY_BLUE 20

extern char Displayed_Msg[];
extern char *other_pi_ts_name;
extern pthread_mutex_t Msg_Lock;
extern pthread_cond_t New_Msg_To_Show;

typedef struct line {
  char *line_txt;
  struct line *next;
} Line_Node_t;

typedef struct {
  int num_lines;
  Line_Node_t *first_line;
} Msg_Print_Details_t;

Msg_Print_Details_t Msg_Print_Details;

/* Internal function prototypes */
static void show_prompt_window(WINDOW *prompt_win, PANEL *ui_panel, bool logs_visible);
static void show_msg_display(PANEL *ui_panel, LOGWINDOW *log);
static int get_user_msg(WINDOW *prompt_win, char *msg, int max_msg_sz);
static void graphics_loop(WINDOW *ui_win, PANEL *ui_panel, LOGWINDOW *log);
static void show_log_window(int* scroll_top, LOGWINDOW *log);
static void scroll_log_window(int c, int *scroll_top, LOGWINDOW *log);
static void build_and_send_message(WINDOW *m_win, char *hostname, int port, char *msg_text);
static void reset_prompt_window(WINDOW *prompt_win);
static char collect_chars(WINDOW *ui_window, char *msg_buf, int msg_buf_sz);
static void *check_message_update(void *arg);
static void perform_msg_update(PANEL *ui_panel, LOGWINDOW *log);
static void wrap_msg();
static void traverse_lines_and_write(int y_center);
static void clear_prev_lines(int y_center, int num_lines);

// Get ncurses variables initialized. Set up log window so that other startup
// details can be logged
void Setup_Graphics(LOGWINDOW *log) {
  initscr();
  set_escdelay(25); // do not wait very long after an escape character before interpreting as a full sequence
  // main_panel = new_panel(stdscr); // create a panel for stdscrn; future panels will be on top of this one
  log->log_lines = LOG_SCROLLBACK;
  log->frame_h = LINES/2;
  log->frame_w = COLS;
  log->frame = newwin(log->frame_h, log->frame_w, 0, 0); // set the log window frame
  log->pan = new_panel(log->frame);
  log->pad_w = log->frame_w - 2;
  log->log_h = log->frame_h - 2;
  log->pad = newpad(log->log_lines, log->pad_w);
  scrollok(log->pad, TRUE);
  update_panels();
  doupdate();
  cbreak(); // disable terminal line buffering
  noecho(); // do not print typed characters to the screen
  keypad(stdscr, TRUE); // Enable number/arrow keys for stdscr
  curs_set(0); // Do not display a cursor
}

void Cleanup_Graphics(WINDOW *ui_win, PANEL *ui_panel, LOGWINDOW *log) {
  if (log->pan) {
    del_panel(log->pan);
  }
  if (log->pad) {
    delwin(log->pad);
  }
  if (log->frame) {
    delwin(log->frame);
  }


  if (ui_panel) {
    del_panel(ui_panel);
  }
  if (ui_win) {
    delwin(ui_win);
  }

  bkgd(COLOR_PAIR(0));
  clear();
  refresh();
  endwin();
}

// Take in log window, initialize stdscr and the panels
void Start_Graphics(LOGWINDOW *log) {
  // Set up colors
  if (!has_colors()) {
    endwin();
    printf("Terminal does not support custom colors.\n");
    return;
  }
  start_color();

  if (can_change_color()) {
    logft(INFO, "can change colors");
  } else {
    logft(INFO, "cannot change colors");
  }

  // init_color(MY_BLUE, 23, 795, 1000);

  // Define the foreground and background color pair, apply it to the entire screen background
  init_pair(1, COLOR_BLACK, COLOR_MAGENTA);

  // Set up a window that takes up the bottom half of the screen, for message input
  int y_start = LINES / 2;
  WINDOW *ui_win = newwin(LINES - y_start, COLS, y_start, 0);
  keypad(ui_win, TRUE);
  PANEL *ui_panel = new_panel(ui_win);

  // Display a generic message
  char *displayed_msg = "Welcome! Press space key to start sending a message :)";
  strncpy (Displayed_Msg, displayed_msg, MAX_MESSAGE_LENGTH);
  Msg_Print_Details.first_line = NULL;
  Msg_Print_Details.num_lines = 0;
  wrap_msg();
  logft(INFO, "made %d lines for welcome message", Msg_Print_Details.num_lines);

  show_msg_display(ui_panel, log);

  pthread_t check_msg_update_tid;
  DSP_MSG_ARGS dsp_msg_args = {ui_panel, log};
  pthread_create(&check_msg_update_tid, NULL, check_message_update,
                 &dsp_msg_args);

  graphics_loop(ui_win, ui_panel, log);
}

static void *check_message_update(void *arg) {
  DSP_MSG_ARGS panels;
  if (arg != NULL) {
    panels = *((DSP_MSG_ARGS *) arg);
  } else {
    return NULL;
  }

  // char prev_msg[MAX_MESSAGE_LENGTH];
  // strncpy(prev_msg, Displayed_Msg, MAX_MESSAGE_LENGTH);

  // struct timespec ts;
  // ts.tv_sec = 0;
  // ts.tv_nsec = 500000000L;

  while (true) {
    pthread_mutex_lock(&Msg_Lock);
    // release the mutex and wait. Upon return, the mutex will be locked again and owned by this thread
    pthread_cond_wait(&New_Msg_To_Show, &Msg_Lock);
    perform_msg_update(panels.ui_panel, panels.log);
    pthread_mutex_unlock(&Msg_Lock);

    // if (strncmp(prev_msg, Displayed_Msg, MAX_MESSAGE_LENGTH) != 0) {
    //   logft(INFO, "New message detected! Updating display.");
    //   perform_msg_update(panels.ui_panel, panels.log);
    //   strncpy(prev_msg, Displayed_Msg, MAX_MESSAGE_LENGTH);
    // }
    // nanosleep(&ts, NULL);
  }

  return NULL;
}

static void perform_msg_update(PANEL *ui_panel, LOGWINDOW *log) {
  // Neither visible: center of screen
  // Both visible: bottom of screen (must close UI before logs)
  // only UI: top
  // only logs: bottom
  if (ui_panel == NULL || log == NULL) {
    return;
  }
  bool ui_visible = !panel_hidden(ui_panel);
  bool log_visible = !panel_hidden(log->pan);
  int prev_num_lines = Msg_Print_Details.num_lines;

  wrap_msg();
  if (log_visible) {
    // Update bottom of screen
    // update_panels();
    // move(LINES * 3 / 4, 0);
    // clrtoeol();
    clear_prev_lines(LINES * 3 / 4, prev_num_lines);
    traverse_lines_and_write(LINES * 3 / 4);
    // mvprintw(LINES * 3 / 4, (COLS - strlen(Displayed_Msg)) / 2, "%s", Displayed_Msg);
    update_panels();
    doupdate();
  } else if (ui_visible) {
    // Update top of screen
    // move(LINES / 4, 0);
    // clrtoeol();
    clear_prev_lines(LINES / 4, prev_num_lines);
    traverse_lines_and_write(LINES / 4);
    // mvprintw(LINES / 4, (COLS - strlen(Displayed_Msg)) / 2, "%s", Displayed_Msg);
    update_panels();
    doupdate();
  } else {
    // clear_prev_lines(LINES / 2, prev_num_lines);
    show_msg_display(ui_panel, log);
  }
}

static void clear_prev_lines(int y_center, int num_lines) {
  int y_pos = y_center - Msg_Print_Details.num_lines / 2;
  while(num_lines > 0) {
    move(y_pos, 0);
    clrtoeol();
    num_lines--;
  }
}

static void free_prev_msg() {
  Line_Node_t *line_node = Msg_Print_Details.first_line;
  Line_Node_t *next_node;
  while (line_node != NULL)
  {
    next_node = line_node->next;
    free(line_node->line_txt);
    free(line_node);
    line_node = next_node;
  }
  Msg_Print_Details.num_lines = 0;
  Msg_Print_Details.first_line = NULL;
}

static void wrap_msg() {
  int msg_len = strlen(Displayed_Msg);
  int line_max_width = COLS - 2;
  int idx_offset_frm_start = line_max_width;
  int line_start = 0; // Index in Displayed_Msg where the current line beigns
  Line_Node_t *prev_node = NULL;

  free_prev_msg();

  while (line_start + idx_offset_frm_start < msg_len)
  {
    char *line_txt = malloc(line_max_width);
    while (Displayed_Msg[line_start + idx_offset_frm_start] != ' ' &&
           idx_offset_frm_start > 0) {
      idx_offset_frm_start--;
    }

    if (idx_offset_frm_start > 0) {
      strncpy(line_txt, Displayed_Msg + line_start, idx_offset_frm_start);
      line_txt[idx_offset_frm_start] = '\0';
      line_start += idx_offset_frm_start + 1; // skip over space
    } else {
      // No spaces, so just fill line_txt
      strncpy(line_txt, Displayed_Msg + line_start, line_max_width);
      line_txt[line_max_width] = '\0';
      line_start += line_max_width;
    }
    idx_offset_frm_start = line_max_width - 1;

    /* Add the line to the linked list*/
    Line_Node_t *line_node = malloc(sizeof(Line_Node_t));
    line_node->line_txt = line_txt;
    line_node->next = NULL;
    if (prev_node == NULL) {
      Msg_Print_Details.first_line = line_node;
    } else {
      prev_node->next = line_node;
    }
    prev_node = line_node;
    Msg_Print_Details.num_lines++;
  }

  // Put the rest of the message in the last line
  char *line_txt = malloc(COLS);
  strncpy(line_txt, Displayed_Msg + line_start, COLS - 1);
  Line_Node_t *line_node = malloc(sizeof(Line_Node_t));
  line_node->line_txt = line_txt;
  line_node->next = NULL;
  if (prev_node == NULL) {
    Msg_Print_Details.first_line = line_node;
  } else {
    prev_node->next = line_node;
  }
  prev_node = line_node;
  Msg_Print_Details.num_lines++;
}

static void graphics_loop(WINDOW *ui_win, PANEL *ui_panel, LOGWINDOW *log) {
  int c;
  char input_msg[MAX_MESSAGE_LENGTH];
  bool logs_visible = FALSE;
  int ui_received = NO_USER_INPUT;
  // Make getch() time out so that we can check if the message display needs
  // to be updated. Note this only applies to stdscr
  // timeout(10);

  // GENIUS: initialize a variable to keep track of the scroll state
  int scroll_top = 0;

  while (true) {
    c = getch();
    if (c == KEY_F(1)) {
      break;
    }
    if (c == ' ') {
      show_prompt_window(ui_win, ui_panel, logs_visible);
      ui_received = get_user_msg(ui_win, input_msg, sizeof(input_msg));
      if (ui_received == NEW_USER_INPUT) {
        build_and_send_message(ui_win, other_pi_ts_name, DEFAULT_PORT, input_msg);
      }
      if (logs_visible) {
        hide_panel(ui_panel);
        update_panels();
        doupdate();
      } else {
        show_msg_display(ui_panel, log);
      }
    } else if (c == 'l' || c == 'L') {
      logs_visible ? show_msg_display( ui_panel, log)
                   : show_log_window(&scroll_top, log);
      logs_visible = !logs_visible;
    } else if (logs_visible && (c == KEY_UP || c == KEY_DOWN)) {
      scroll_log_window(c, &scroll_top, log);
    }
  }
  Cleanup_Graphics(ui_win, ui_panel, log);
}

static void build_and_send_message(WINDOW *m_win, char *hostname, int port, char *msg_text) {
  static int msg_id = 0;
  // Turn the message text into a message_t struct
  const size_t msg_len = strlen(msg_text);
  logft(INFO, "allocating memory for a message of length %d", msg_len);
  update_panels();
  doupdate();
  // Get a newline in there
  wprintw(m_win, "\n");
  message_t *msg = malloc(sizeof(message_t) + msg_len * sizeof(char));
  if (!msg) {
    logperrf("`malloc` call failed");
    logft(ERROR, "abandoning message send");
    wprintw(m_win, "Failed to allocate memory for the message (something is catastrophically wrong).");
    update_panels();
    doupdate();
  }
  msg->id = msg_id++;
  msg->len = msg_len;
  memcpy (msg->data, msg_text, msg_len);

  if (Deliver_Message(hostname, port, msg) == 0) {
    wprintw(m_win, "Message successfully sent! Press any key to continue.");
  } else {
    // TODO: what do we do in this case?
    wprintw(m_win, "Message failed to send. Check the log for info. Press any key to continue.");
  }
  free(msg);

  update_panels();
  doupdate();
  noecho(); wgetch(m_win); echo();
  curs_set(0);
}

static void show_log_window(int* scroll_top, LOGWINDOW *log) {
  // Move the message down so that it is still visible and centered in stdscr
  erase();
  traverse_lines_and_write(LINES * 3 / 4);
  // mvprintw(LINES * 3 / 4, (COLS - strlen(Displayed_Msg)) / 2, "%s", Displayed_Msg);

  // Compute scroll_top to show the most recent part of the log
  int lp = get_lines_printed();
  int min = log->log_lines < lp ? log->log_lines : lp;
  *scroll_top = (lp < log->log_h) ? 0 : min - (log->log_h);

  // Show the log panel
  show_panel(log->pan);
  update_panels();

  // Show the pad
  pnoutrefresh(
    log->pad,
    *scroll_top, 0, // pad top left
    1, 1, // screen top left, gives a border
    log->log_h, log->pad_w // screen bottom right
  );

  // show_panel(log->pan) NOTE: do we need this? it doesn't do anything right now
  doupdate();
}

void scroll_log_window(int c, int *scroll_top, LOGWINDOW *log) {
  int lp = get_lines_printed();
  int min = log->log_lines < lp ? log->log_lines : lp;
  if (c == KEY_UP && *scroll_top > 0) {
    *scroll_top -= 1;
  } else if (c == KEY_DOWN && *scroll_top + log->log_h < min) {
    *scroll_top += 1;
  }

  update_panels();

  pnoutrefresh(
    log->pad,
    *scroll_top, 0, // pad top left
    1, 1, // screen top left
    log->log_h, log->pad_w // screen bottom right
  );

  doupdate();
}

static void show_msg_display(PANEL *ui_panel, LOGWINDOW *log) {
  char *instructions1 = "Press 'l' to hide/show logs";
  char *instructions2 = "Press 'F1' to quit";
  erase();
  noecho();
  curs_set(0);
  bkgd(COLOR_PAIR(1));
  hide_panel(ui_panel);
  hide_panel(log->pan);

  traverse_lines_and_write(LINES / 2);
  mvprintw(LINES - 2, 0, "%s", instructions1);
  mvprintw(LINES - 1, 0, "%s", instructions2);

  // Refresh stdscr
  update_panels();
  doupdate();
}

static void traverse_lines_and_write(int y_center) {
  logft(INFO, "num_lines is %d", Msg_Print_Details.num_lines);
  int y_pos = y_center - Msg_Print_Details.num_lines / 2;
  int x_pos = 0;
  Line_Node_t *line_node = Msg_Print_Details.first_line;
  while (line_node != NULL)
  {
    x_pos = (COLS - strlen(line_node->line_txt)) / 2;
    // move(y_pos, 0);
    // clrtoeol();
    mvprintw(y_pos, x_pos, "%s", line_node->line_txt);
    line_node = line_node->next;
    y_pos++;
  }
}

// Shows the ui_panel for user input and moves the existing message up so it is
// still visible
static void show_prompt_window(WINDOW *prompt_win, PANEL *ui_panel, bool logs_visible) {
  // Prompt for message in new window
  // mvwprintw(prompt_win, 1, 0, "Start typing your message. Press esc to exit: ");
  curs_set(1);
  echo();

  // Move the message up so that it is still visible and centered in stdscr
  if (!logs_visible) {
    erase();
    traverse_lines_and_write(LINES / 4);
    // mvprintw(LINES / 4, (COLS - strlen(Displayed_Msg)) / 2, "%s", Displayed_Msg);
  }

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
    wprintw(prompt_win, "You entered: %s\nSend it? [y/n] ", candidate_msg);
    update_panels();
    doupdate();
    while ((confirm_char = wgetch(prompt_win)) != 'y' && confirm_char != 'Y' &&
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

// FIX: because i am collecting charaters with wgetch() to allow the user to escape
// at any time, backspace does not work. Either handle that on its own or see about
// using forms, which may or may not be well-suited but does also handle arrow keys
static char collect_chars(WINDOW *ui_window, char *msg_buf, int msg_buf_sz) {
  noecho(); // Disable echo, we will be the echo-ers
  curs_set(1);
  int cur_sz = 0;
  int c;
  int start_x, start_y;
  getyx(ui_window, start_y, start_x);
  while ((c = wgetch(ui_window)) != KEY_ESC && c != '\n' && cur_sz < msg_buf_sz) {
    if (c == KEY_BACKSPACE || c == 127 || c == '\b') {
      // Backspace!! delete last character and erase it from screen
      if (cur_sz > 0) {
        // update_panels();
        msg_buf[cur_sz--] = '\0';
        mvwdelch(ui_window, start_y, start_x + cur_sz);
        wnoutrefresh(ui_window);
      }
    } else {
      msg_buf[cur_sz++] = c;
      waddch(ui_window, c);
    }
    update_panels();
    doupdate();
  }

  if (cur_sz == msg_buf_sz) {
    msg_buf[msg_buf_sz - 1] = '\0';
  } else {
    msg_buf[cur_sz] = '\0';
  }
  waddch(ui_window, '\n');
  echo();

  // Return the last character read
  return c;
}
