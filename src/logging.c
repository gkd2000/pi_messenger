#include <stdio.h>
#include <stdarg.h>
#include <time.h>
#include <errno.h>
#include <string.h>
#include <logging.h>
#include <panel.h>
#include <pthread.h>

extern unsigned char verbosity;
extern WINDOW *log_win; //TODO: replace with lw defined below

// log_window_t *lw;

// typedef struct {
//   WINDOW *win;
//   WINDOW *pad;
// } log_window_t;

static const char *log_file_path = "log.txt"; // the log file
static pthread_mutex_t log_mtx = PTHREAD_MUTEX_INITIALIZER; // so only one thread tries to print log messages at a time
static char time_out[32]; // static buffer to write the time into when logging for simplicity

void set_log_win(WINDOW *w) {
  log_win = w;
}

// void reset_log_win() {
// log_win = lw.pad;
// }

//TODO: how do pads work?
// void init_log_window(int scrollback) {
//   int screen_h, screen_w;
//   getmaxyx(stdscr, screen_h, screen_w);
//   WINDOW *log_win = newwin(screen_h/2 - 1, screen_w, 0,0);
//   WINDOW *pad = newpad(scrollback, screen_w);
// }

// void scroll_log_up() {
//
// }

char *curr_time_formatted() {
  time_t now = time(NULL);

  if (now == (time_t)(-1)) {
    wprintw(log_win, "`time(NULL)` call failed.\n");
    strncpy(time_out, "(failed to get time)", sizeof(time_out)-1);
    return time_out;
  }

  struct tm *local_time = gmtime(&now); // probably want UTC because the pis will be in different time zones
  strftime(time_out, sizeof(time_out), "(%Y-%m-%d) %H:%M:%S", local_time);
  return time_out;
}

const char *format_level(unsigned char level) {
  switch (level) {
    case ALWAYS:
      return "[LOG]  ";
      break;
    case ERROR:
      return "[ERROR]";
      break;
    case WARN:
      return "[WARN] ";
      break;
    case INFO:
      return "[INFO] ";
      break;
    default:
      return "";
      break;
  }
  return "";
}

void log_to_file(const char* time_str, const char* level_str, char* log_format, va_list args) {
  FILE *log_fptr = fopen(log_file_path, "a");

  if (!log_fptr) {
    wprintw(log_win, "%s [ERROR] ", time_str);
    wprintw(log_win, "%s", "failed to open the log file");
    return;
  }

  fprintf(log_fptr, "%s %s ", time_str, level_str);
  vfprintf(log_fptr, log_format, args);
  fprintf(log_fptr, "\n");

  fclose(log_fptr);
}

// NOTE: it would probably be much more efficent to write to a log buffer, then have the log buffer write
// in batches, because we're doing a lot of opening and closing files, locking and unlocking the mutex, etc
void logft(unsigned char level, char* log_format, ...) {
  if (level > verbosity) {
    return;
  }

  va_list args;
  va_start(args, log_format); // get all the arguments in the ... fields

  const char *time_str = curr_time_formatted();
  const char *level_str = format_level(level);

  pthread_mutex_lock(&log_mtx); // lock the mutex so other threads don't write at the same time

  // print to log
  wprintw(log_win, "%s %s ", time_str, level_str);
  vw_printw(log_win, log_format, args);
  wprintw(log_win, "\n");
  // VINCENT: i commented these out because i was getting weird behavior where when the -v flag was enabled,
  // the "Message successfully sent!" output to the ui panel was being printed twice. Not sure why, but
  // this seems to fix it without messing up the logs
  // update_panels();
  // doupdate();
  // NOTE: don't need to update the panels because they will be updated when we show the log panel anyway

  // save to file
  log_to_file(time_str, level_str, log_format, args);

  pthread_mutex_unlock(&log_mtx);
}

// essentially a perror wrapper
void logperrf(char* log_format, ...) {
  const char *time_str = curr_time_formatted();

  va_list args;
  va_start(args, log_format);

  pthread_mutex_lock(&log_mtx);
  wprintw(log_win, "%s [ERROR] ", time_str);
  vw_printw(log_win, log_format, args);
  wprintw(log_win, ": %s\n", strerror(errno));
  // NOTE: don't need to update the panels because they will be updated when we show the log panel anyway 

  pthread_mutex_unlock(&log_mtx);
}
