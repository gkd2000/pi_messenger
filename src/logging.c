#include <stdio.h>
#include <stdarg.h>
#include <time.h>
#include <errno.h>
#include <string.h>
#include <logging.h>
#include <panel.h>
#include <pthread.h>

extern unsigned char verbosity;
extern WINDOW *log_win;

static pthread_mutex_t log_mtx = PTHREAD_MUTEX_INITIALIZER; // so only one thread tries to print log messages at a time

void set_log_win(WINDOW *w) {
  log_win = w;
}

void format_curr_time(char* buff, size_t buff_size) {
  time_t now = time(NULL);

  if (now == (time_t)(-1)) {
    fprintf(stderr, "`time(NULL)` call failed.");
    buff = "(failed to get time)";
  }
  else {
    struct tm *local_time = gmtime(&now); // probably want UTC because the pis will be in different time zones
    strftime(buff, buff_size, "(%Y-%m-%d) %H:%M:%S", local_time);
  }
}

void logft(unsigned char level, char* log_format, ...) {
  if (level > verbosity) {
    return;
  }

  //FILE *file_out = NULL; // TODO: log file?

  va_list args;
  va_start(args, log_format); // get all the arguments in the ... fields

  char *level_str = "";
  char time_str[64];
  format_curr_time(time_str, 64);

  // level formatting
  switch (level) {
    case ALWAYS:
      level_str = "[LOG]  ";
      break;
    case ERROR:
      level_str = "[ERROR]";
      break;
    case WARN:
      level_str = "[WARN] ";
      break;
    case INFO:
      level_str = "[INFO] ";
      break;
    default:
      // BUG:this will corrupt the hell out of the ncurses window if it ever happens
      fprintf(stderr, "Unknown warning level of %d when logging. Log was:\n", level);
      vfprintf(stderr, log_format, args);
  }

  // print the log to stdout/stderr
  // fprintf(term_out, "%s %s ", time_str, level_str);
  // vfprintf(term_out, log_format, args);
  // fprintf(term_out, "\n");

  pthread_mutex_lock(&log_mtx); // lock the mutex so other threads don't write at the same time
  wprintw(log_win, "%s %s ", time_str, level_str);
  vw_printw(log_win, log_format, args);
  wprintw(log_win, "\n");
  // VINCENT: i commented these out because i was getting weird behavior where when the -v flag was enabled,
  // the "Message successfully sent!" output to the ui panel was being printed twice. Not sure why, but
  // this seems to fix it without messing up the logs
  // update_panels();
  // doupdate();
  // NOTE: don't need to update the panels because they will be updated when we show the log panel anyway
  pthread_mutex_unlock(&log_mtx);
}

// essentially a perror wrapper
void logperrf(char* log_format, ...) {
  char time_str[64];
  format_curr_time(time_str, 64);

  va_list args;
  va_start(args, log_format);


  pthread_mutex_lock(&log_mtx);
  wprintw(log_win, "%s [ERROR] ", time_str);
  vw_printw(log_win, log_format, args);
  wprintw(log_win, ": %s\n", strerror(errno));
  // NOTE: don't need to update the panels because they will be updated when we show the log panel anyway
  pthread_mutex_unlock(&log_mtx);
}
