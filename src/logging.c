#include <stdio.h>
#include <stdarg.h>
#include <time.h>
#include <errno.h>
#include <string.h>

extern unsigned char verbosity;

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

int logft(unsigned char level, char* log_format, ...) {
  if (level > verbosity) {
    return 0;
  }

  FILE *term_out = stderr; // where to output the error messages
  //FILE *file_out = NULL; // TODO: log file?
  
  va_list args;
  va_start(args, log_format); // get all the arguments in the ... fields

  char *level_str = "";
  char time_str[64];
  format_curr_time(time_str, 64);

  // level formatting
  switch (level) {
    case 0:
      level_str = "[ERROR]";
      break;
    case 1:
      level_str = "[WARN] ";
      break;
    case 2:
      level_str = "[INFO] ";
      term_out = stdout; // INFO level logs can be printed just through stdout
      break;
    default:
      fprintf(stderr, "Unknown warning level of %d when logging. Log was:\n", level);
      vfprintf(stderr, log_format, args);
      return -1;
  }

  // print the log
  fprintf(term_out, "%s %s ", time_str, level_str);
  vfprintf(term_out, log_format, args);
  fprintf(term_out, "\n");
  return 0;
}

// essentially a perror wrapper
void logperrf(char* log_format, ...) {
  char time_str[64];
  format_curr_time(time_str, 64);

  va_list args;
  va_start(args, log_format);

  fprintf(stderr, "%s [ERROR] ", time_str);
  vfprintf(stderr, log_format, args);
  fprintf(stderr, ": %s\n", strerror(errno));
}
