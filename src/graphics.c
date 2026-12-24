#include <graphics.h>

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
static void graphics_loop(WINDOW *ui_win, PANEL *ui_panel, LOGWINDOW *log, WINDOW *usage_win, PANEL *usage_panel);
static void show_log_window(int* scroll_top, LOGWINDOW *log);
static void scroll_log_window(int c, int *scroll_top, LOGWINDOW *log);
static void build_and_send_message(WINDOW *m_win, char *hostname, int port, char *msg_text);
static void *check_message_update(void *arg);
static void perform_msg_update(PANEL *ui_panel, LOGWINDOW *log);
static void wrap_msg();
static void traverse_lines_and_write(int y_center);
static void clear_prev_lines(int y_center, int num_lines);
static void init_usage(WINDOW *win);
static void random_color_generator(int color_id);

// Get ncurses variables initialized. Set up log window so that other startup
// details can be logged
void Setup_Graphics(LOGWINDOW *log) {
  initscr();
  set_escdelay(25); // do not wait very long after an escape character before interpreting as a full sequence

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

  enum {
    Blue = 20,
    Green,
    Bubblegum_Tint,
    Darth_Red,
    Toffee_Brown,
    Light_Bronze,
    Blackberry_Cream,
    Soft_Blush,
    Charcoal,
    Cotton_Candy,
    Forest_Green,
    Lime,
  };

  srand(time(NULL));
  random_color_generator(RAND_FOREGROUND_COLOR_ID);
  random_color_generator(RAND_BACKGROUND_COLOR_ID);

  init_color(Blue, 23, 795, 1000);
  init_color(Green, 136, 856, 136);
  init_color(Bubblegum_Tint, 1000, 510, 627);
  init_color(Darth_Red, 510, 0, 0);
  init_color(Toffee_Brown, 619, 384, 250);
  init_color(Light_Bronze, 870, 643, 494);
  init_color(Blackberry_Cream, 290, 98, 258);
  init_color(Soft_Blush, 960, 866, 866);
  init_color(Charcoal, 325, 301, 337);
  init_color(Cotton_Candy, 1000, 600, 694);
  init_color(Forest_Green, 27, 333, 231);
  init_color(Lime, 807, 831, 415);

  // Define some default color palettes
  init_pair(1, Charcoal, Cotton_Candy);
  init_pair(2, Blue, COLOR_BLACK);
  init_pair(3, Green, COLOR_BLACK);
  init_pair(4, Bubblegum_Tint, Darth_Red);
  init_pair(5, Light_Bronze, Toffee_Brown);
  init_pair(6, Soft_Blush, Blackberry_Cream);
  init_pair(7, Lime, Forest_Green);
  init_pair(RAND_PAIR_ID, RAND_FOREGROUND_COLOR_ID, RAND_BACKGROUND_COLOR_ID);
  bkgd(COLOR_PAIR(1));

  // Set up a window that takes up the bottom half of the screen, for message input
  int y_start = LINES / 2;
  WINDOW *ui_win = newwin(LINES - y_start, COLS, y_start, 0);
  keypad(ui_win, TRUE);
  scrollok(ui_win, TRUE);
  PANEL *ui_panel = new_panel(ui_win);

  // Set up a window in the bottom left corner of the screen, for usage
  WINDOW *usage_win = newwin(USAGE_LINES, COLS, LINES - USAGE_LINES, 0);
  PANEL *usage_panel = new_panel(usage_win);
  hide_panel(usage_panel);
  init_usage(usage_win);

  // Display a generic message
  char *displayed_msg = "Welcome! Press space key to start sending a message :)";
  strncpy (Displayed_Msg, displayed_msg, MAX_MESSAGE_LENGTH);
  Msg_Print_Details.first_line = NULL;
  Msg_Print_Details.num_lines = 0;
  wrap_msg();

  show_msg_display(ui_panel, log);

  pthread_t check_msg_update_tid;
  DSP_MSG_ARGS dsp_msg_args = {ui_panel, log};
  pthread_create(&check_msg_update_tid, NULL, check_message_update,
                 &dsp_msg_args);

  graphics_loop(ui_win, ui_panel, log, usage_win, usage_panel);
}

static void random_color_generator(int color_id) {
  int r = rand() % 1001;
  int b = rand() % 1001;
  int g = rand() % 1001;
  char *color_id_txt;
  switch(color_id) {
    case RAND_BACKGROUND_COLOR_ID:
      color_id_txt = "background";
      break;
    case RAND_FOREGROUND_COLOR_ID:
      color_id_txt = "foreground";
      break;
    default:
      color_id_txt = "unknown purpose";
      break;
  }
  logft(INFO, "Generating %s color with r: %d, b: %d, g: %d",
        color_id_txt, r, b, g);

  init_color(color_id, r, b, g);
}

static void init_usage(WINDOW *win) {
  wbkgd(win, COLOR_PAIR(1));

  char *usages[] = {
    "Press 'l' to hide/show logs",
    "Press 'F1' to quit",
    "Press 'c' to change color scheme",
    "Press 'u' to hide/show usage info"
  };

  for (int y = 0; y < USAGE_LINES; y++) {
    mvwprintw(win, y, 0, "%s", usages[y]);
  }
}

static void *check_message_update(void *arg) {
  DSP_MSG_ARGS panels;
  if (arg != NULL) {
    panels = *((DSP_MSG_ARGS *) arg);
  } else {
    return NULL;
  }

  while (true) {
    pthread_mutex_lock(&Msg_Lock);
    // release the mutex and wait. Upon return, the mutex will be locked again and owned by this thread
    pthread_cond_wait(&New_Msg_To_Show, &Msg_Lock);
    perform_msg_update(panels.ui_panel, panels.log);
    pthread_mutex_unlock(&Msg_Lock);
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
    clear_prev_lines(LINES * 3 / 4, prev_num_lines);
    traverse_lines_and_write(LINES * 3 / 4);
    update_panels();
    doupdate();
  } else if (ui_visible) {
    // Update top of screen
    clear_prev_lines(LINES / 4, prev_num_lines);
    traverse_lines_and_write(LINES / 4);
    update_panels();
    doupdate();
  } else {
    show_msg_display(ui_panel, log);
  }
}

static void clear_prev_lines(int y_center, int num_lines) {
  int y_pos = y_center - num_lines / 2;
  while(num_lines > 0) {
    move(y_pos, 0);
    clrtoeol();
    num_lines--;
    y_pos++;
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

static void graphics_loop(WINDOW *ui_win, PANEL *ui_panel, LOGWINDOW *log,
                          WINDOW *usage_win, PANEL *usage_panel) {
  int c;
  char input_msg[MAX_MESSAGE_LENGTH];
  bool logs_visible = FALSE;
  int ui_received = NO_USER_INPUT;
  int cur_color = 1;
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
      if (logs_visible) {
        show_msg_display(ui_panel, log);
      } else {
        hide_panel(usage_panel);
        show_log_window(&scroll_top, log);
      }
      logs_visible = !logs_visible;
    } else if (logs_visible && (c == KEY_UP || c == KEY_DOWN)) {
      scroll_log_window(c, &scroll_top, log);
    } else if (c == 'C' || c == 'c') {
      cur_color = (cur_color % RAND_PAIR_ID) + 1;
      bkgd(COLOR_PAIR(cur_color));
      wbkgd(usage_win, COLOR_PAIR(cur_color));
    } else if (c == 'r' || c == 'R') {
      random_color_generator(RAND_FOREGROUND_COLOR_ID);
      random_color_generator(RAND_BACKGROUND_COLOR_ID);
      bkgd(COLOR_PAIR(RAND_PAIR_ID));
      wbkgd(usage_win, COLOR_PAIR(RAND_PAIR_ID));
      update_panels();
      doupdate();
      cur_color = RAND_PAIR_ID;
    } else if (c == 'u' || c == 'U') {
      if (panel_hidden(usage_panel) && !logs_visible) {
        show_panel(usage_panel);
      } else {
        hide_panel(usage_panel);
      }
      update_panels();
      doupdate();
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
  char *usage_msg = "Press 'u' to hide/show usage info";
  erase();
  noecho();
  curs_set(0);
  // bkgd(COLOR_PAIR(1));
  hide_panel(ui_panel);
  hide_panel(log->pan);

  traverse_lines_and_write(LINES / 2);
  mvprintw(LINES - 1, 0, "%s", usage_msg);

  // Refresh stdscr
  update_panels();
  doupdate();
}

// Writes the lines in Msg_Print_Details to stdscr. Assumes that the previous
// text on stdscr has been cleared
static void traverse_lines_and_write(int y_center) {
  int y_pos = y_center - Msg_Print_Details.num_lines / 2;
  int x_pos = 0;
  Line_Node_t *line_node = Msg_Print_Details.first_line;
  while (line_node != NULL)
  {
    x_pos = (COLS - strlen(line_node->line_txt)) / 2;
    mvprintw(y_pos, x_pos, "%s", line_node->line_txt);
    line_node = line_node->next;
    y_pos++;
  }
}

// Shows the ui_panel for user input and moves the existing message up so it is
// still visible
static void show_prompt_window(WINDOW *prompt_win, PANEL *ui_panel, bool logs_visible) {
  // Prompt for message in new window
  curs_set(1);
  echo();

  // Move the message up so that it is still visible and centered in stdscr
  if (!logs_visible) {
    erase();
    traverse_lines_and_write(LINES / 4);
  }

  werase(prompt_win);
  mvwprintw(prompt_win, 1, 0, "Start typing your message: ");
  show_panel(ui_panel);
  update_panels();
  doupdate();
}

static int get_user_msg(WINDOW *prompt_win, char *msg, int max_msg_sz) {
  char confirm_char;
  char candidate_msg[MAX_MESSAGE_LENGTH];

  wgetnstr(prompt_win, candidate_msg, sizeof(candidate_msg));
  wprintw(prompt_win, "You entered: %s\nSend it? [y/n] ", candidate_msg);
  update_panels();
  doupdate();
  logft(INFO, "1 candidate_msg: %s, length %d", candidate_msg, strlen(candidate_msg));

  wgetnstr(prompt_win, &confirm_char, 1);
  logft(INFO, "2 candidate_msg: %s, length %d", candidate_msg, strlen(candidate_msg));
  while (confirm_char != 'y' && confirm_char != 'Y' &&
         confirm_char != 'n' && confirm_char != 'N') {
    wprintw(prompt_win, "Please enter y or n: ");
    update_panels();
    doupdate();
    wgetnstr(prompt_win, &confirm_char, 1);
  }
  logft(INFO, "3 candidate_msg: %s, length %d", candidate_msg, strlen(candidate_msg));

  if (confirm_char == 'y' || confirm_char == 'Y') {
    logft(INFO, "got message %s", candidate_msg);
    strncpy (msg, candidate_msg, max_msg_sz);
    logft(INFO, "msg contains %s", msg);
    return NEW_USER_INPUT;
  } else {
    return NO_USER_INPUT;
  }
}
